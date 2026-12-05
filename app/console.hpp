#ifndef LHM_CONSOLE_HPP
#define LHM_CONSOLE_HPP

#include "TreatmentManagementComponent/LHMManagementSystem.hpp"
#include "EmailDeliveryComponent/EmailDelivery.hpp"
#include "SMSDeliveryComponent/SMSDelivery.hpp"

#include <cctype>
#include <istream>
#include <memory>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>

inline bool readConsoleInput(std::istream& input, std::string& value)
{
    if (!std::getline(input, value))
    {
        return false;
    }
    const auto first = value.find_first_not_of(" \t\r");
    if (first == std::string::npos)
    {
        value.clear();
    }
    else
    {
        value = value.substr(first, value.find_last_not_of(" \t\r") - first + 1);
    }
    return value != "q" && value != "Q";
}

inline void runTreatmentDurationUpdates(std::istream& input, std::ostream& output,
                                        LHMManagementSystem& system, const DeliveryLog& deliveries)
{
    std::string courseID;
    for (;;)
    {
        output << "\nCourse ID (Q to quit) > " << std::flush;
        if (!readConsoleInput(input, courseID))
        {
            return;
        }
        const auto course = system.getTreatmentCourse(courseID);
        if (!course)
        {
            output << "COURSE_NOT_FOUND. No matching course.\n";
            continue;
        }

        const int currentDays = course->getPlannedTreatmentDuration().getDays();
        output << courseID << " currently has " << currentDays
               << (currentDays == 1 ? " planned day.\n" : " planned days.\n");
        output << "New total in whole days (Q to quit) > " << std::flush;
        std::string inputDuration;
        if (!readConsoleInput(input, inputDuration))
        {
            return;
        }
        std::istringstream number(inputDuration);
        int days;
        char extra;
        if (!(number >> days) || (number >> extra))
        {
            output << "Enter a whole number of days within the supported integer range. Select the course to retry.\n";
            continue;
        }

        const auto result = system.updateTreatmentDuration(courseID, Duration{days});
        if (result == UpdateResult::COURSE_NOT_FOUND)
        {
            output << "COURSE_NOT_FOUND. This course is no longer available.\n";
            continue;
        }
        if (result == UpdateResult::INVALID_DURATION)
        {
            output << "INVALID_DURATION. The total must be at least one day.\n";
            continue;
        }

        output << "UPDATED " << courseID << " to " << days << (days == 1 ? " day.\n" : " days.\n") << std::flush;
        const auto previousCount = deliveries.size();
        const auto failures = system.sendPendingNotifications();
        for (auto i = previousCount; i < deliveries.size(); ++i)
        {
            const auto& record = deliveries[i];
            output << "Simulated " << (record.channel == DeliveryChannel::Email ? "email" : "SMS")
                   << " to " << record.recipient->getRecipientID() << " (" << record.destination << ")\n"
                   << record.message << '\n';
        }
        if (failures > 0)
        {
            output << "Failed notification deliveries: " << failures << ". The updated duration is saved.\n";
        }
        else if (deliveries.size() == previousCount)
        {
            output << "No notifications recorded for this update.\n";
        }
    }
}

inline void runApplication(std::istream& input, std::ostream& output)
{
    output << "LHM - Update treatment duration\n"
           << "Notification preset for this session: email, sms or off. Press Enter for email.\n";
    std::string notificationData;
    for (;;)
    {
        output << "Preset (Q to quit) > " << std::flush;
        if (!readConsoleInput(input, notificationData))
        {
            return;
        }
        for (char& letter : notificationData)
        {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
        if (notificationData.empty())
        {
            notificationData = "email";
        }
        if (notificationData == "email" || notificationData == "sms" || notificationData == "off")
        {
            break;
        }
        output << "Choose email, sms or off.\n";
    }

    const auto currentPractitioner = std::make_shared<const Practitioner>("P01", "Robin Bell");
    const auto otherPractitioner = std::make_shared<const Practitioner>("P02", "Sam Park", "sam@example.test");
    const auto muhammad = std::make_shared<const Client>("C01", "Muhammad", "muhammad@example.test", "+44 7700 900101");
    const auto qasim = std::make_shared<const Client>("C02", "Qasim", std::nullopt, "+44 7700 900102");
    const std::string firstCourseID = "TC-101";
    const std::string secondCourseID = "TC-102";
    TreatmentCourseRegister courseRegister;
    courseRegister.add(TreatmentCourse{firstCourseID, Duration{10}, muhammad, currentPractitioner, {otherPractitioner}});
    courseRegister.add(TreatmentCourse{secondCourseID, Duration{30}, qasim, currentPractitioner});

    DeliveryLog deliveries;
    std::shared_ptr<NotificationDelivery> delivery;
    if (notificationData == "sms")
    {
        delivery = std::make_shared<SMSDelivery>(deliveries);
    }
    else
    {
        delivery = std::make_shared<EmailDelivery>(deliveries);
    }
    auto notificationService = std::make_shared<DurationChangeNotificationService>(delivery);
    NotificationSettings notificationSettings{currentPractitioner->getRecipientID(), notificationData != "off",
                                              {muhammad->getRecipientID(), qasim->getRecipientID()}, {otherPractitioner->getRecipientID()}};
    LHMManagementSystem system{courseRegister, notificationService, notificationSettings};
    output << "Acting practitioner: " << currentPractitioner->getRecipientID() << " | Notifications: " << notificationData << '\n'
           << "Sample courses: " << firstCourseID << " (client " << muhammad->getRecipientID() << "), "
           << secondCourseID << " (client " << qasim->getRecipientID() << ")\n";
    runTreatmentDurationUpdates(input, output, system, deliveries);
}

#endif
