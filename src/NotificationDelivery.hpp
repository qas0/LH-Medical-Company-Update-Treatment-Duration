#ifndef LHM_NOTIFICATION_DELIVERY_HPP
#define LHM_NOTIFICATION_DELIVERY_HPP

#include <memory>
#include <optional>
#include <string>
#include <vector>

class Person;

class NotificationDelivery
{
public:
    virtual ~NotificationDelivery() = default;
    virtual std::optional<std::string> getDestination(const Person& recipient) const = 0;
    virtual void deliver(std::shared_ptr<const Person> recipient, const std::string& message) = 0;
};

enum class DeliveryChannel { Email, SMS };

struct DeliveryRecord
{
    DeliveryChannel channel;
    std::shared_ptr<const Person> recipient;
    std::string destination;
    std::string message;
};

using DeliveryLog = std::vector<DeliveryRecord>;

#endif
