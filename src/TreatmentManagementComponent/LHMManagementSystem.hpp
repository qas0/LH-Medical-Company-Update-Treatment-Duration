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
        const std::string id = course.getCourseID();
         if (!courses.emplace(id, std::make_shared<TreatmentCourse>(std::move(course))).second)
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
    LHMManagementSystem(TreatmentCourseRegister& courses, std::shared_ptr<TreatmentNotificationService> service,
                        NotificationSettings settings = {})
        : courses(courses), notificationService(std::move(service)), settings(std::move(settings))
    {
        if (!notificationService)
        {
            throw std::invalid_argument("A management system requires a notification service.");
        }
        if (this->settings.notificationsEnabled && this->settings.currentPractitionerID.empty())
        {
            throw std::invalid_argument("Notifications require the updating practitioner's ID.");
        }
    }

    LHMManagementSystem(const LHMManagementSystem&) = delete;

    std::shared_ptr<const TreatmentCourse> getTreatmentCourse(const std::string& courseID) const
    {
        return courses.find(courseID);
    }

    UpdateResult updateTreatmentDuration(const std::string& courseID, Duration newDuration)
    {
        const auto course = courses.findForUpdate(courseID);
        if (!course)
        {
            return UpdateResult::COURSE_NOT_FOUND;
        }
        if (!newDuration.isPositive())
        {
            return UpdateResult::INVALID_DURATION;
        }

        if (settings.notificationsEnabled)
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
            const auto id = person->getRecipientID();
            const bool isClient = dynamic_cast<const Client*>(person.get()) != nullptr;
            if (!isClient && id == settings.currentPractitionerID)
            {
                continue;
            }
            const auto& selected = isClient ? settings.selectedClientIDs : settings.selectedPractitionerIDs;
            if (!selected.count(id))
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

    TreatmentCourseRegister& courses;
    const std::shared_ptr<TreatmentNotificationService> notificationService;
    const NotificationSettings settings;
    std::vector<PendingDurationChange> pendingChanges;
};

#endif
