#ifndef LHM_SMS_DELIVERY_HPP
#define LHM_SMS_DELIVERY_HPP

#include "NotificationDelivery.hpp"
#include "TreatmentManagementComponent/TreatmentManagement.hpp"

#include <stdexcept>

class SMSDelivery : public NotificationDelivery
{
public:
    explicit SMSDelivery(DeliveryLog& log) : log(log)
    {
    }

    std::optional<std::string> getDestination(const Person& recipient) const override
    {
        return recipient.getMobileNumber();
    }

    void deliver(std::shared_ptr<const Person> recipient, const std::string& message) override
    {
        if (!recipient)
        {
            throw std::invalid_argument("SMS delivery requires a recipient.");
        }
        const auto mobileNumber = getDestination(*recipient);
        if (mobileNumber)
        {
            log.push_back({DeliveryChannel::SMS, recipient, *mobileNumber, message});
        }
    }

private:
    DeliveryLog& log;
};

#endif
