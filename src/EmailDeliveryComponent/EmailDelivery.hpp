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

    void deliver(std::shared_ptr<const Person> recipient, const std::string& message) override
    {
        if (!recipient)
        {
            throw std::invalid_argument("Email delivery requires a recipient.");
        }
        const auto address = recipient->getEmailAddress();
        if (address)
        {
            log.push_back({DeliveryChannel::Email, recipient, *address, message});
        }
    }

private:
    DeliveryLog& log;
};

#endif
