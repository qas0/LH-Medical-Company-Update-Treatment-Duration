#include "console.hpp"
#include "TreatmentManagementComponent/TreatmentManagement.hpp"
#include "TreatmentManagementComponent/LHMManagementSystem.hpp"
#include "DurationNotificationComponent/TreatmentNotificationService.hpp"
#include "EmailDeliveryComponent/EmailDelivery.hpp"
#include "SMSDeliveryComponent/SMSDelivery.hpp"

#include <algorithm>
#include <iostream>
#include <limits>
#include <memory>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <vector>

static_assert(!std::is_constructible_v<Duration, double>, "D01: reject double day counts");
static_assert(!std::is_constructible_v<Duration, float>, "D01: reject float day counts");
static_assert(!std::is_constructible_v<Duration, long double>, "D01: reject long double day counts");
static_assert(std::is_constructible_v<Duration, int>, "Whole-day proposals must remain available");

static_assert(UpdateResult::UPDATED != UpdateResult::COURSE_NOT_FOUND &&
              UpdateResult::UPDATED != UpdateResult::INVALID_DURATION &&
              UpdateResult::COURSE_NOT_FOUND != UpdateResult::INVALID_DURATION,
              "Each update outcome must be distinguishable.");

static_assert(std::is_abstract_v<Person>, "Person must be an abstract class.");
static_assert(std::has_virtual_destructor_v<Person>, "Person must support polymorphic destruction.");
static_assert(std::is_abstract_v<NotificationDelivery>, "Delivery must be an interface.");
static_assert(std::is_abstract_v<TreatmentNotificationService>, "The service base must be abstract.");
static_assert(!std::is_default_constructible_v<DurationChangeNotificationService>,
              "A service needs a delivery at construction.");

bool checkStartupTitle()
{
    std::stringstream output;
    runConsole(output);

    std::string firstLine;
    std::getline(output, firstLine);
    if (firstLine != "LHM - Update treatment duration")
    {
        std::cerr << "FAIL: unexpected startup title. Received '" << firstLine << "'\n";
        return false;
    }

    return true;
}

bool checkDuration(int days, bool expectedPositive)
{
    const Duration duration{days};
    if (duration.getDays() != days)
    {
        std::cerr << "FAIL: expected " << days << " days, got " << duration.getDays() << '\n';
        return false;
    }
    if (duration.isPositive() != expectedPositive)
    {
        std::cerr << "FAIL: isPositive() for " << days << " days should be "
                  << std::boolalpha << expectedPositive << '\n';
        return false;
    }

    return true;
}

bool checkRecipient(const Person& person, const std::string& expectedID,
                    const std::optional<std::string>& expectedEmail,
                    const std::optional<std::string>& expectedMobile)
{
    if (person.getRecipientID() != expectedID)
    {
        std::cerr << "FAIL: expected recipient " << expectedID << ", got " << person.getRecipientID() << '\n';
        return false;
    }
    if (person.getEmailAddress() != expectedEmail || person.getMobileNumber() != expectedMobile)
    {
        std::cerr << "FAIL: unexpected contact details for " << expectedID << '\n';
        return false;
    }

    return true;
}

bool checkPeople()
{
    const std::string email = "alex@example.test";
    const std::string mobile = "+44 7700 900123";
    const Client emailOnly{"C01", "Alex Lane", email};
    const Practitioner mobileOnly{"P01", "Alex Lane", std::nullopt, mobile};
    const Client neither{"C02", "Robin Bell"};
    const Practitioner both{"P02", "Taylor West", email, mobile};
    const Client emptyEmail{"C03", "Morgan Day", "", mobile};
    const Practitioner blankMobile{"P03", "Sam Park", email, " \t"};

    return checkRecipient(emailOnly, "C01", email, std::nullopt) &&
           checkRecipient(mobileOnly, "P01", std::nullopt, mobile) &&
           checkRecipient(neither, "C02", std::nullopt, std::nullopt) &&
           checkRecipient(both, "P02", email, mobile) &&
           checkRecipient(emptyEmail, "C03", std::nullopt, mobile) &&
           checkRecipient(blankMobile, "P03", email, std::nullopt);
}

template<typename Operation>
bool rejectsInvalidArgument(Operation attempt)
{
    try
    {
        attempt();
    }
    catch (const std::invalid_argument&)
    {
        return true;
    }
    return false;
}

bool checkCase(bool passed, const std::string& description)
{
    if (!passed)
    {
        std::cerr << "FAIL: " << description << '\n';
    }
    return passed;
}

bool hasParticipants(const TreatmentCourse& course,
                     const std::vector<std::shared_ptr<const Person>>& expected)
{
    const auto actual = course.getParticipants();
    return std::is_permutation(actual.begin(), actual.end(), expected.begin(), expected.end());
}

bool checkCourses()
{
    const auto client = std::make_shared<Client>("01", "Alex Lane");
    const auto contact = std::make_shared<Practitioner>("01", "Robin Bell");
    const auto nurse = std::make_shared<Practitioner>("02", "Taylor West");
    const auto surgeon = std::make_shared<Practitioner>("03", "Morgan Day");
    const auto sameNurseID = std::make_shared<Practitioner>("02", "Taylor West");

    TreatmentCourse first{"COURSE-A", Duration{10}, client, contact};
    TreatmentCourse second{"COURSE-B", Duration{30}, client, contact,
                           {nurse, contact, surgeon, nurse, sameNurseID}};

    if (!checkCase(first.getCourseID() == "COURSE-A" &&
                         first.getPlannedTreatmentDuration().getDays() == 10 &&
                         hasParticipants(first, {client, contact}),
                         "Course with its client and contact practitioner only") ||
        !checkCase(hasParticipants(second, {client, contact, nurse, surgeon}),
                         "Shared people and distinct care-team members appear once"))
    {
        return false;
    }

    first.updateDuration(Duration{12});
    if (!checkCase(first.getPlannedTreatmentDuration().getDays() == 12 &&
                         second.getPlannedTreatmentDuration().getDays() == 30,
                         "Replacing 10 with 12 affects only the selected course"))
    {
        return false;
    }

    for (int days : {0, -1})
    {
        const bool invalidStart = rejectsInvalidArgument([&] {
            TreatmentCourse invalid{"COURSE-C", Duration{days}, client, contact};
        });
        const bool invalidUpdate = rejectsInvalidArgument([&] { first.updateDuration(Duration{days}); });
        if (!checkCase(invalidStart, "Reject initial duration " + std::to_string(days)) ||
            !checkCase(invalidUpdate && first.getPlannedTreatmentDuration().getDays() == 12,
                             "Reject update to " + std::to_string(days) + " and preserve 12"))
        {
            return false;
        }
    }

    first.updateDuration(Duration{1});
    return checkCase(first.getPlannedTreatmentDuration().getDays() == 1,
                           "Allow a shorter course of one day") &&
           checkCase(rejectsInvalidArgument([&] {
               TreatmentCourse invalid{"COURSE-C", Duration{1}, nullptr, contact};
           }), "Reject missing client") &&
           checkCase(rejectsInvalidArgument([&] {
               TreatmentCourse invalid{"COURSE-C", Duration{1}, client, nullptr};
           }), "Reject missing contact practitioner") &&
           checkCase(rejectsInvalidArgument([&] {
               TreatmentCourse invalid{"COURSE-C", Duration{1}, client, contact, {nurse, nullptr}};
           }), "Reject a missing practitioner in the care team");
}

bool checkDeliveries()
{
    DeliveryLog log;
    EmailDelivery email{log};
    SMSDelivery sms{log};
    NotificationDelivery& emailChannel = email;
    NotificationDelivery& smsChannel = sms;

    const auto client = std::make_shared<Client>("01", "Alex Lane", "shared@example.test", "+44 7700 900010");
    const auto practitioner = std::make_shared<Practitioner>("01", "Robin Bell", "shared@example.test", "+44 7700 900010");
    const auto emailOnly = std::make_shared<Client>("02", "Sam Park", "sam@example.test", " ");
    const auto mobileOnly = std::make_shared<Practitioner>("03", "Morgan Day", std::nullopt, "+44 7700 900011");
    const auto neither = std::make_shared<Client>("04", "Taylor West");

    std::string message = "Course A\nNew planned duration: 12 days.";
    emailChannel.deliver(client, message);
    message = "Course B: 5 days.";
    smsChannel.deliver(practitioner, message);
    if (!checkCase(log.size() == 2 &&
                   log[0].channel == DeliveryChannel::Email && log[0].recipient == client &&
                   log[0].destination == "shared@example.test" &&
                   log[0].message == "Course A\nNew planned duration: 12 days.",
                   "Email records the client, email address and original message") ||
        !checkCase(log[1].channel == DeliveryChannel::SMS && log[1].recipient == practitioner &&
                   log[1].destination == "+44 7700 900010" && log[1].message == "Course B: 5 days.",
                   "SMS records the correct practitioner even when recipient IDs match"))
    {
        return false;
    }

    emailChannel.deliver(mobileOnly, "Missing email");
    smsChannel.deliver(emailOnly, "Missing mobile");
    emailChannel.deliver(neither, "Missing both");
    smsChannel.deliver(neither, "Missing both");
    if (!checkCase(log.size() == 2 && log[0].recipient == client && log[1].recipient == practitioner,
                   "Missing channel contact skips delivery and preserves earlier records"))
    {
        return false;
    }

    emailChannel.deliver(emailOnly, "One email");
    smsChannel.deliver(mobileOnly, "One SMS");
    if (!checkCase(log.size() == 4 && log[2].recipient == emailOnly &&
                   log[2].destination == "sam@example.test" && log[2].message == "One email" &&
                   log[3].recipient == mobileOnly && log[3].destination == "+44 7700 900011" &&
                   log[3].message == "One SMS",
                   "Each channel can deliver when only its own contact detail exists"))
    {
        return false;
    }

    DeliveryLog freshLog;
    EmailDelivery freshEmail{freshLog};
    freshEmail.deliver(client, "New run");
    return checkCase(rejectsInvalidArgument([&] { emailChannel.deliver(nullptr, "No recipient"); }) &&
                     rejectsInvalidArgument([&] { smsChannel.deliver(nullptr, "No recipient"); }) &&
                     log.size() == 4, "Both channels reject an absent recipient before recording") &&
           checkCase(freshLog.size() == 1 && freshLog[0].message == "New run" && log.size() == 4,
                     "Independent simulations keep separate delivery histories");
}

bool checkNotificationServices()
{
    DeliveryLog log;
    auto email = std::make_shared<EmailDelivery>(log);
    auto sms = std::make_shared<SMSDelivery>(log);
    const std::weak_ptr<NotificationDelivery> originalEmail = email;
    const auto client = std::make_shared<Client>("C06", "Alex Lane", "alex@example.test", "+44 7700 900010");
    const auto emailOnly = std::make_shared<Practitioner>("P06", "Sam Park", "sam@example.test");

    if (!checkCase(rejectsInvalidArgument([] { DurationChangeNotificationService invalid{nullptr}; }),
                   "A service cannot start without a delivery"))
    {
        return false;
    }

    {
        DurationChangeNotificationService first{email};
        DurationChangeNotificationService second{email};
        TreatmentNotificationService& service = first;
        email.reset();

        service.sendNotification(client, "Course A\n12 days");
        if (!checkCase(log.size() == 1 && log[0].recipient == client &&
                       log[0].channel == DeliveryChannel::Email &&
                       log[0].message == "Treatment duration updated\nCourse A\n12 days",
                       "A call through the base adds the heading and preserves the whole message"))
        {
            return false;
        }

        service.setDelivery(sms);
        service.sendNotification(client, "12 days");
        second.sendNotification(emailOnly, "7 days");
        if (!checkCase(!originalEmail.expired() && log.size() == 3 &&
                       log[1].channel == DeliveryChannel::SMS && log[1].recipient == client &&
                       log[1].message == "Treatment duration updated\n12 days" &&
                       log[2].channel == DeliveryChannel::Email && log[2].recipient == emailOnly &&
                       log[2].message == "Treatment duration updated\n7 days",
                       "Switching one service to SMS leaves the other on the shared email delivery"))
        {
            return false;
        }

        if (!checkCase(rejectsInvalidArgument([&] { service.setDelivery(nullptr); }),
                       "A service rejects an empty replacement delivery"))
        {
            return false;
        }
        service.sendNotification(client, "Still on SMS");
        if (!checkCase(log.size() == 4 && log.back().channel == DeliveryChannel::SMS &&
                       log.back().message == "Treatment duration updated\nStill on SMS",
                       "An invalid switch preserves the previous active delivery"))
        {
            return false;
        }

        service.sendNotification(emailOnly, "Missing mobile");
        if (!checkCase(log.size() == 4, "The service uses only its active channel") ||
            !checkCase(rejectsInvalidArgument([&] { service.sendNotification(nullptr, "No person"); }) &&
                       log.size() == 4, "A notification requires a recipient"))
        {
            return false;
        }

        second.setDelivery(sms);
        if (!checkCase(originalEmail.expired(), "The former delivery is released when its final owner switches"))
        {
            return false;
        }
    }

    sms->deliver(client, "Standalone");
    return checkCase(log.size() == 5 && log.back().message == "Standalone" &&
                     log.back().channel == DeliveryChannel::SMS,
                     "An externally held delivery can outlive every service");
}

bool checkManagementSystem()
{
    const auto client = std::make_shared<Client>("C01", "Alex Lane", "alex@example.test");
    const auto practitioner = std::make_shared<Practitioner>("P01", "Robin Bell", "robin@example.test");
    TreatmentCourseRegister courses;
    courses.add(TreatmentCourse{"A", Duration{10}, client, practitioner});
    courses.add(TreatmentCourse{"B", Duration{30}, client, practitioner});
    DeliveryLog log;
    auto service = std::make_shared<DurationChangeNotificationService>(std::make_shared<EmailDelivery>(log));
    const std::weak_ptr<TreatmentNotificationService> configuredService = service;
    LHMManagementSystem system{courses, service};

    if (!checkCase(rejectsInvalidArgument([&] { LHMManagementSystem invalid{courses, nullptr}; }),
                   "Every management system requires one configured service") ||
        !checkCase(rejectsInvalidArgument([&] {
            courses.add(TreatmentCourse{"A", Duration{99}, client, practitioner});
        }), "A duplicate course ID cannot replace the existing record"))
    {
        return false;
    }

    const auto first = system.getTreatmentCourse("A");
    const auto second = system.getTreatmentCourse("B");
    if (!checkCase(first && first->getCourseID() == "A" && first->getPlannedTreatmentDuration().getDays() == 10 &&
                   second && second->getCourseID() == "B" && second->getPlannedTreatmentDuration().getDays() == 30 &&
                   !system.getTreatmentCourse("missing"), "Lookup returns the matching course or no course"))
    {
        return false;
    }

    LHMManagementSystem otherSystem{courses, service};
    service.reset();
    if (!checkCase(!configuredService.expired(), "Both management systems can share one live service") ||
        !checkCase(system.updateTreatmentDuration("A", Duration{12}) == UpdateResult::UPDATED &&
                   otherSystem.getTreatmentCourse("A") == first && first->getPlannedTreatmentDuration().getDays() == 12 &&
                   hasParticipants(*first, {client, practitioner}) && system.getTreatmentCourse("B") == second &&
                   second->getPlannedTreatmentDuration().getDays() == 30,
                   "Two systems see the new total on the selected course and preserve its participants") ||
        !checkCase(otherSystem.updateTreatmentDuration("A", Duration{1}) == UpdateResult::UPDATED &&
                   first->getPlannedTreatmentDuration().getDays() == 1, "A valid update can shorten the course to one day"))
    {
        return false;
    }

    const auto previousDeliveries = log.size();
    for (const int days : {0, -1})
    {
        if (!checkCase(system.updateTreatmentDuration("A", Duration{days}) == UpdateResult::INVALID_DURATION &&
                       first->getPlannedTreatmentDuration().getDays() == 1 && log.size() == previousDeliveries,
                       "Reject " + std::to_string(days) + " days without changing the course or sending a message"))
        {
            return false;
        }
    }

    const auto displayedCourse = system.getTreatmentCourse("A");
    courses.remove("A");
    return checkCase(displayedCourse == first &&
                     system.updateTreatmentDuration("A", Duration{8}) == UpdateResult::COURSE_NOT_FOUND &&
                     displayedCourse->getPlannedTreatmentDuration().getDays() == 1 && !system.getTreatmentCourse("A"),
                     "A previously retrieved course can disappear before the update") &&
           checkCase(system.updateTreatmentDuration("missing", Duration{0}) == UpdateResult::COURSE_NOT_FOUND &&
                     second->getPlannedTreatmentDuration().getDays() == 30 && log.size() == previousDeliveries,
                     "A missing course takes precedence over an invalid duration and produces no side effects");
}

int main()
{
    if (!checkStartupTitle())
    {
        return 1;
    }

    struct DurationCase
    {
        int days;
        bool expectedPositive;
    };
    const DurationCase cases[] = {
        {std::numeric_limits<int>::min(), false},
        {-1, false},
        {0, false},
        {1, true},
        {12, true},
        {std::numeric_limits<int>::max(), true}
    };

    for (const DurationCase& example : cases)
    {
        if (!checkDuration(example.days, example.expectedPositive))
        {
            return 1;
        }
    }
    if (!checkPeople() || !checkCourses() || !checkDeliveries() || !checkNotificationServices() ||
        !checkManagementSystem())
    {
        return 1;
    }
    std::cout << "All LHM tests passed.\n";
    return 0;
}
