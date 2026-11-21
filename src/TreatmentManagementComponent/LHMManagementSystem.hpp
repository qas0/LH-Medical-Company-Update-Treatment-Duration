#ifndef LHM_MANAGEMENT_SYSTEM_HPP
#define LHM_MANAGEMENT_SYSTEM_HPP

#include "TreatmentManagement.hpp"
#include "DurationNotificationComponent/TreatmentNotificationService.hpp"

#include <map>
#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

class TreatmentCourseRegister
{
public:
    void add(TreatmentCourse course)
    {
        const std::string id = course.getCourseID();
        if (!courses.emplace(id, std::make_shared<TreatmentCourse>(std::move(course))).second)
        {
            throw std::invalid_argument("A course with this ID is already registered.");
        }
    }

    void remove(const std::string& courseID)
    {
        courses.erase(courseID);
    }

    std::shared_ptr<TreatmentCourse> find(const std::string& courseID) const
    {
        const auto entry = courses.find(courseID);
        if (entry == courses.end())
        {
            return nullptr;
        }
        return entry->second;
    }

private:
    std::map<std::string, std::shared_ptr<TreatmentCourse>> courses;
};

class LHMManagementSystem
{
public:
    LHMManagementSystem(TreatmentCourseRegister& courses, std::shared_ptr<TreatmentNotificationService> service)
        : courses(courses), notificationService(std::move(service))
    {
        if (!notificationService)
        {
            throw std::invalid_argument("A management system requires a notification service.");
        }
    }

    std::shared_ptr<const TreatmentCourse> getTreatmentCourse(const std::string& courseID) const
    {
        return courses.find(courseID);
    }

    UpdateResult updateTreatmentDuration(const std::string& courseID, Duration newDuration)
    {
        const auto course = courses.find(courseID);
        if (!course)
        {
            return UpdateResult::COURSE_NOT_FOUND;
        }
        if (!newDuration.isPositive())
        {
            return UpdateResult::INVALID_DURATION;
        }

        course->updateDuration(newDuration);
        return UpdateResult::UPDATED;
    }

private:
    TreatmentCourseRegister& courses;
    const std::shared_ptr<TreatmentNotificationService> notificationService;
};

#endif
