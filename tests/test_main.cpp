#include "console.hpp"
#include "TreatmentManagementComponent/TreatmentManagement.hpp"

#include <iostream>
#include <limits>
#include <optional>
#include <sstream>
#include <string>
#include <type_traits>

static_assert(UpdateResult::UPDATED != UpdateResult::COURSE_NOT_FOUND &&
              UpdateResult::UPDATED != UpdateResult::INVALID_DURATION &&
              UpdateResult::COURSE_NOT_FOUND != UpdateResult::INVALID_DURATION,
              "Each update outcome must be distinguishable.");

static_assert(std::is_abstract_v<Person>, "Person must be an abstract class.");
static_assert(std::has_virtual_destructor_v<Person>, "Person must support polymorphic destruction.");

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

    std::cout << "PASS: console displays the treatment duration title\n";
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

    std::cout << "PASS: " << days << " days preserved, isPositive() = "
              << std::boolalpha << expectedPositive << '\n';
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

    std::cout << "PASS: recipient ID and contact details for " << expectedID << '\n';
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
    if (!checkPeople())
    {
        return 1;
    }
    return 0;
}
