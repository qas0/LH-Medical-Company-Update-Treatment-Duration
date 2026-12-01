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

inline bool readConsoleEntry(std::istream& input, std::string& value)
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

inline void runCourseUpdates(std::istream& input, std::ostream& output,
                             LHMManagementSystem& system, const DeliveryLog& deliveries)
{
    std::string courseID;
    for (;;)
    {
        output << "\nCourse ID (Q to quit) > " << std::flush;
        if (!readConsoleEntry(input, courseID))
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
        std::string entry;
        if (!readConsoleEntry(input, entry))
        {
            return;
        }
        std::istringstream number(entry);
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

inline void runConsole(std::istream& input, std::ostream& output)
{
    output << "LHM - Update treatment duration\n"
           << "Notification preset for this session: email, sms or off. Press Enter for email.\n";
    std::string preset;
    for (;;)
    {
        output << "Preset (Q to quit) > " << std::flush;
        if (!readConsoleEntry(input, preset))
        {
            return;
        }
        for (char& letter : preset)
        {
            letter = static_cast<char>(std::tolower(static_cast<unsigned char>(letter)));
        }
        if (preset.empty())
        {
            preset = "email";
        }
        if (preset == "email" || preset == "sms" || preset == "off")
        {
            break;
        }
        output << "Choose email, sms or off.\n";
    }

    const auto actor = std::make_shared<const Practitioner>("P01", "Robin Bell");
    const auto colleague = std::make_shared<const Practitioner>("P02", "Sam Park", "sam@example.test");
    const auto alex = std::make_shared<const Client>("C01", "Alex Lane", "alex@example.test", "+44 7700 900101");
    const auto taylor = std::make_shared<const Client>("C02", "Taylor West", std::nullopt, "+44 7700 900102");
    const std::string firstCourse = "TC-101";
    const std::string secondCourse = "TC-102";
    TreatmentCourseRegister courses;
    courses.add(TreatmentCourse{firstCourse, Duration{10}, alex, actor, {colleague}});
    courses.add(TreatmentCourse{secondCourse, Duration{30}, taylor, actor});

    DeliveryLog deliveries;
    std::shared_ptr<NotificationDelivery> delivery;
    if (preset == "sms")
    {
        delivery = std::make_shared<SMSDelivery>(deliveries);
    }
    else
    {
        delivery = std::make_shared<EmailDelivery>(deliveries);
    }
    auto service = std::make_shared<DurationChangeNotificationService>(delivery);
    NotificationSettings settings{actor->getRecipientID(), preset != "off",
                                  {alex->getRecipientID(), taylor->getRecipientID()}, {colleague->getRecipientID()}};
    LHMManagementSystem system{courses, service, settings};
    output << "Acting practitioner: " << actor->getRecipientID() << " | Notifications: " << preset << '\n'
           << "Sample courses: " << firstCourse << " (client " << alex->getRecipientID() << "), "
           << secondCourse << " (client " << taylor->getRecipientID() << ")\n";
    runCourseUpdates(input, output, system, deliveries);
}

#endif
