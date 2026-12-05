#ifndef LHM_TREATMENT_MANAGEMENT_HPP
#define LHM_TREATMENT_MANAGEMENT_HPP

#include <limits>
#include <memory>
#include <optional>
#include <set>
#include <stdexcept>
#include <string>
#include <type_traits>
#include <utility>
#include <vector>

class Duration
{
public:
    Duration(bool) = delete;
    Duration(char) = delete;
    Duration(wchar_t) = delete;
    Duration(char16_t) = delete;
    Duration(char32_t) = delete;

    template<typename Integer, typename = std::enable_if_t<std::is_integral_v<Integer>>>
    explicit Duration(Integer value)
    {
        constexpr int minimum = std::numeric_limits<int>::min();
        constexpr int maximum = std::numeric_limits<int>::max();
        bool fits;
        if constexpr (std::is_signed_v<Integer>)
        {
            fits = value >= minimum && value <= maximum;
        }
        else
        {
            fits = value <= static_cast<unsigned int>(maximum);
        }
        if (!fits)
        {
            throw std::out_of_range("Day count is outside the supported integer range.");
        }
        days = static_cast<int>(value);
    }

    int getDays() const
    {
        return days;
    }

    bool isPositive() const
    {
        return days > 0;
    }

private:
    int days;
};

enum class UpdateResult
{
    UPDATED,
    COURSE_NOT_FOUND,
    INVALID_DURATION
};

class Person
{
public:
    virtual ~Person() = default;
    Person& operator=(const Person&) = delete;
    virtual std::string getRecipientID() const = 0;

    std::optional<std::string> getEmailAddress() const
    {
        return emailAddress;
    }

    std::optional<std::string> getMobileNumber() const
    {
        return mobileNumber;
    }

protected:
    Person(const std::string& name, const std::optional<std::string>& emailAddress,
           const std::optional<std::string>& mobileNumber)
        : name(name), emailAddress(recordedContact(emailAddress)), mobileNumber(recordedContact(mobileNumber))
    {
    }

private:
    std::string name;
    std::optional<std::string> emailAddress;
    std::optional<std::string> mobileNumber;

    static std::optional<std::string> recordedContact(const std::optional<std::string>& contact)
    {
        if (contact && contact->find_first_not_of(" \t\n\r\f\v") == std::string::npos)
        {
            return std::nullopt;
        }
        return contact;
    }
};

class Client : public Person
{
public:
    Client(const std::string& clientID, const std::string& name,
           const std::optional<std::string>& emailAddress = std::nullopt,
           const std::optional<std::string>& mobileNumber = std::nullopt)
        : Person(name, emailAddress, mobileNumber), clientID(clientID)
    {
    }

    std::string getRecipientID() const override
    {
        return clientID;
    }

private:
    const std::string clientID;
};

class Practitioner : public Person
{
public:
    Practitioner(const std::string& practitionerID, const std::string& name,
                 const std::optional<std::string>& emailAddress = std::nullopt,
                 const std::optional<std::string>& mobileNumber = std::nullopt)
        : Person(name, emailAddress, mobileNumber), practitionerID(practitionerID)
    {
    }

    std::string getRecipientID() const override
    {
        return practitionerID;
    }

private:
    const std::string practitionerID;
};

class TreatmentCourse
{
public:
    TreatmentCourse(std::string courseID, Duration plannedTreatmentDuration,
                    std::shared_ptr<const Client> client,
                    std::shared_ptr<const Practitioner> contactPractitioner,
                    const std::vector<std::shared_ptr<const Practitioner>>& careTeamMembers = {})
        : courseID(std::move(courseID)), plannedTreatmentDuration(positiveDuration(plannedTreatmentDuration)),
          client(std::move(client)), contactPractitioner(std::move(contactPractitioner))
    {
        if (!this->client || !this->contactPractitioner)
        {
            throw std::invalid_argument("A course requires a client and a contact practitioner.");
        }

        std::set<std::string> practitionerIDs{this->contactPractitioner->getRecipientID()};
        for (const auto& member : careTeamMembers)
        {
            if (!member)
            {
                throw std::invalid_argument("A care-team entry requires a practitioner.");
            }
            if (practitionerIDs.insert(member->getRecipientID()).second)
            {
                this->careTeamMembers.push_back(member);
            }
        }
    }

    std::string getCourseID() const
    {
        return courseID;
    }

    Duration getPlannedTreatmentDuration() const
    {
        return plannedTreatmentDuration;
    }

    void updateDuration(Duration newDuration)
    {
        plannedTreatmentDuration = positiveDuration(newDuration);
    }

    std::vector<std::shared_ptr<const Person>> getParticipants() const
    {
        std::vector<std::shared_ptr<const Person>> participants{client, contactPractitioner};
        participants.insert(participants.end(), careTeamMembers.begin(), careTeamMembers.end());
        return participants;
    }

private:
    static Duration positiveDuration(Duration proposed)
    {
        if (!proposed.isPositive())
        {
            throw std::invalid_argument("A course duration must be positive.");
        }
        return proposed;
    }

    const std::string courseID;
    Duration plannedTreatmentDuration;
    const std::shared_ptr<const Client> client;
    const std::shared_ptr<const Practitioner> contactPractitioner;
    std::vector<std::shared_ptr<const Practitioner>> careTeamMembers;
};

#endif
