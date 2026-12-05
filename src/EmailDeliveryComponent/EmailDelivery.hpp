#ifndef LHM_EMAIL_DELIVERY_HPP
#define LHM_EMAIL_DELIVERY_HPP

#include "NotificationDelivery.hpp"
#include "TreatmentManagementComponent/TreatmentManagement.hpp"

#include <stdexcept>

class EmailDelivery : public NotificationDelivery
{
public:
    explicit EmailDelivery(DeliveryLog& log) : log(log)
    {
    }

    std::optional<std::string> getDestination(const Person& recipient) const override
    {
        return recipient.getEmailAddress();
    }

    void deliver(std::shared_ptr<const Person> recipient, const std::string& message) override
    {
        if (!recipient)
        {
            throw std::invalid_argument("Email delivery requires a recipient.");
        }
        const auto emailAddress = getDestination(*recipient);
        if (emailAddress)
        {
            log.push_back({DeliveryChannel::Email, recipient, *emailAddress, message});
        }
    }

private:
    DeliveryLog& log;
};

#endif
