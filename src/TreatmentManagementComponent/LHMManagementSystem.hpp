#ifndef LHM_MANAGEMENT_SYSTEM_HPP
#define LHM_MANAGEMENT_SYSTEM_HPP

#include "TreatmentManagement.hpp"
#include "DurationNotificationComponent/TreatmentNotificationService.hpp"

#include <cstddef>
#include <exception>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class TreatmentCourseRegister
{
public:
    TreatmentCourseRegister() = default;
    TreatmentCourseRegister(const TreatmentCourseRegister&) = delete;
    TreatmentCourseRegister& operator=(const TreatmentCourseRegister&) = delete;

    void add(TreatmentCourse course)
    {
        const std::string courseID = course.getCourseID();
        if (!courses.emplace(courseID, std::make_shared<TreatmentCourse>(std::move(course))).second)
        {
            throw std::invalid_argument("This course ID has already been used in this register.");
        }
    }

    void remove(const std::string& courseID)
    {
        const auto entry = courses.find(courseID);
        if (entry != courses.end())
        {
            entry->second.reset();
        }
    }

    std::shared_ptr<const TreatmentCourse> find(const std::string& courseID) const
    {
        return findForUpdate(courseID);
    }

private:
    friend class LHMManagementSystem;

    std::shared_ptr<TreatmentCourse> findForUpdate(const std::string& courseID) const
    {
        const auto entry = courses.find(courseID);
        if (entry == courses.end())
        {
            return nullptr;
        }
        return entry->second;
    }

    std::map<std::string, std::shared_ptr<TreatmentCourse>> courses;
};

struct NotificationSettings
{
    std::string currentPractitionerID;
    bool notificationsEnabled = false;
    std::set<std::string> selectedClientIDs;
    std::set<std::string> selectedPractitionerIDs;
};

class LHMManagementSystem
{
public:
    LHMManagementSystem(TreatmentCourseRegister& courseRegister, std::shared_ptr<TreatmentNotificationService> notificationService,
                        NotificationSettings notificationSettings = {})
        : courseRegister(courseRegister), notificationService(std::move(notificationService)),
          notificationSettings(std::move(notificationSettings))
    {
        if (!this->notificationService)
        {
            throw std::invalid_argument("A management system requires a notification service.");
        }
        if (this->notificationSettings.notificationsEnabled && this->notificationSettings.currentPractitionerID.empty())
        {
            throw std::invalid_argument("Notifications require the updating practitioner's ID.");
        }
    }

    LHMManagementSystem(const LHMManagementSystem&) = delete;

    std::shared_ptr<const TreatmentCourse> getTreatmentCourse(const std::string& courseID) const
    {
        return courseRegister.find(courseID);
    }

    UpdateResult updateTreatmentDuration(const std::string& courseID, Duration newDuration)
    {
        const auto course = courseRegister.findForUpdate(courseID);
        if (!course)
        {
            return UpdateResult::COURSE_NOT_FOUND;
        }
        if (!newDuration.isPositive())
        {
            return UpdateResult::INVALID_DURATION;
        }

        if (notificationSettings.notificationsEnabled)
        {
            pendingChanges.push_back({course, newDuration});
        }
        course->updateDuration(newDuration);
        return UpdateResult::UPDATED;
    }

    std::size_t sendPendingNotifications()
    {
        std::vector<PendingDurationChange> confirmed;
        confirmed.swap(pendingChanges);
        std::size_t failures = 0;
        for (const auto& change : confirmed)
        {
            failures += notifyParticipants(change);
        }
        return failures;
    }

private:
    struct PendingDurationChange
    {
        std::shared_ptr<const TreatmentCourse> course;
        Duration newDuration;
    };

    std::vector<std::shared_ptr<const Person>> selectRecipients(const TreatmentCourse& course,
                                                               std::size_t& failures) const
    {
        std::vector<std::shared_ptr<const Person>> recipients;
        for (const auto& person : course.getParticipants())
        {
            const auto recipientID = person->getRecipientID();
            const bool isClient = dynamic_cast<const Client*>(person.get()) != nullptr;
            if (!isClient && recipientID == notificationSettings.currentPractitionerID)
            {
                continue;
            }
            const auto& selected = isClient ? notificationSettings.selectedClientIDs : notificationSettings.selectedPractitionerIDs;
            if (!selected.count(recipientID))
            {
                continue;
            }
            bool contactable;
            try
            {
                contactable = notificationService->canNotify(*person);
            }
            catch (const std::exception&)
            {
                ++failures;
                continue;
            }
            if (contactable)
            {
                recipients.push_back(person);
            }
        }
        return recipients;
    }

    std::size_t notifyParticipants(const PendingDurationChange& change)
    {
        const int days = change.newDuration.getDays();
        const std::string message = "Course " + change.course->getCourseID() + ": " +
                                    std::to_string(days) + (days == 1 ? " day" : " days");
        std::size_t failures = 0;
        for (const auto& recipient : selectRecipients(*change.course, failures))
        {
            try
            {
                notificationService->sendNotification(recipient, message);
            }
            catch (const std::exception&)
            {
                ++failures;
            }
        }
        return failures;
    }

    TreatmentCourseRegister& courseRegister;
    const std::shared_ptr<TreatmentNotificationService> notificationService;
    const NotificationSettings notificationSettings;
    std::vector<PendingDurationChange> pendingChanges;
};

#endif
