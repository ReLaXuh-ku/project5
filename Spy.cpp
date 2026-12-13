#include "Spy.h"

Spy::Spy(
    GameMediator& mediator,
    COORD position,
    int health,
    int armor,
    int attack,
    int range,
    int speed,
    bool is_player
)
    : Unit(
        mediator,
        position,
        health,
        armor,
        attack,
        range,
        speed,
        UnitType::spy,
        is_player
    ),
    stolen_resources(carry_capacity)
{
}

std::shared_ptr<Unit> Spy::clone() const
{
    return std::make_shared<Spy>(*this);
}

void Spy::execute_action(ICombatTarget& target)
{
    steal_resources(target);
}

int Spy::steal_resources(ICombatTarget& target)
{
    if (!is_alive() ||
        target.get_health_value() <= 0 ||
        !can_attack(target.get_position()))
    {
        return 0;
    }

    IResourceContainer* resource_container =
        dynamic_cast<IResourceContainer*>(&target);

    if (resource_container == nullptr ||
        resource_container->is_player_owner() == is_player_unit())
    {
        return 0;
    }

    ResourceStorage& target_storage =
        resource_container->get_storage();

    int stolen_amount = 0;

    // Сначала крадём древесину.
    stolen_amount += target_storage.transfer_to(
        stolen_resources,
        ResourceType::wood,
        target_storage.get_amount(ResourceType::wood)
    );

    // Затем крадём камень, если осталось место.
    stolen_amount += target_storage.transfer_to(
        stolen_resources,
        ResourceType::stone,
        target_storage.get_amount(ResourceType::stone)
    );

    return stolen_amount;
}

int Spy::get_stolen_amount(ResourceType type) const
{
    return stolen_resources.get_amount(type);
}

int Spy::get_total_stolen_amount() const
{
    return stolen_resources.get_total_amount();
}

int Spy::get_free_carry_capacity() const
{
    return stolen_resources.get_free_capacity();
}

const ResourceStorage& Spy::get_stolen_resources() const
{
    return stolen_resources;
}
