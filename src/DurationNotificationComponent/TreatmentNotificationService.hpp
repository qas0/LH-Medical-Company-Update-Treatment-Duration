#ifndef LHM_TREATMENT_NOTIFICATION_SERVICE_HPP
#define LHM_TREATMENT_NOTIFICATION_SERVICE_HPP

#include "NotificationDelivery.hpp"

#include <memory>
#include <stdexcept>
#include <string>
#include <utility>

class TreatmentNotificationService
{
public:
    virtual ~TreatmentNotificationService() = 0;

    void setDelivery(std::shared_ptr<NotificationDelivery> newDelivery)
    {
        if (!newDelivery)
        {
            throw std::invalid_argument("A notification service requires a delivery.");
        }
        delivery = std::move(newDelivery);
    }

    bool canNotify(const Person& recipient) const
    {
        return delivery->getDestination(recipient).has_value();
    }

    virtual void sendNotification(std::shared_ptr<const Person> recipient, const std::string& message)
    {
        if (!recipient)
        {
            throw std::invalid_argument("A notification requires a recipient.");
        }
        delivery->deliver(std::move(recipient), message);
    }

protected:
    explicit TreatmentNotificationService(std::shared_ptr<NotificationDelivery> initialDelivery)
    {
        setDelivery(std::move(initialDelivery));
    }

private:
    std::shared_ptr<NotificationDelivery> delivery;
};

inline TreatmentNotificationService::~TreatmentNotificationService() = default;

class DurationChangeNotificationService : public TreatmentNotificationService
{
public:
    explicit DurationChangeNotificationService(std::shared_ptr<NotificationDelivery> initialDelivery)
        : TreatmentNotificationService(std::move(initialDelivery))
    {
    }

    void sendNotification(std::shared_ptr<const Person> recipient, const std::string& message) override
    {
        TreatmentNotificationService::sendNotification(std::move(recipient), "Treatment duration updated\n" + message);
    }
};

#endif
