#ifndef LHM_TREATMENT_MANAGEMENT_HPP
#define LHM_TREATMENT_MANAGEMENT_HPP

#include <optional>
#include <string>

class Duration
{
public:
    explicit Duration(int days) : days(days)
    {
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
    Person(const std::string& name, const std::optional<std::string>& email,
           const std::optional<std::string>& mobile)
        : name(name), emailAddress(recordedContact(email)), mobileNumber(recordedContact(mobile))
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
           const std::optional<std::string>& email = std::nullopt,
           const std::optional<std::string>& mobile = std::nullopt)
        : Person(name, email, mobile), clientID(clientID)
    {
    }

    std::string getRecipientID() const override
    {
        return clientID;
    }

private:
    std::string clientID;
};

class Practitioner : public Person
{
public:
    Practitioner(const std::string& practitionerID, const std::string& name,
                 const std::optional<std::string>& email = std::nullopt,
                 const std::optional<std::string>& mobile = std::nullopt)
        : Person(name, email, mobile), practitionerID(practitionerID)
    {
    }

    std::string getRecipientID() const override
    {
        return practitionerID;
    }

private:
    std::string practitionerID;
};

#endif
