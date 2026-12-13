#include "Worker.h"

#include <algorithm>
#include <limits>
#include <optional>

#include "EventType.h"
#include "GameEvent.h"

namespace
{
    bool is_gathering_task(WorkerTaskType task)
    {
        return task == WorkerTaskType::gathering_wood ||
            task == WorkerTaskType::gathering_stone;
    }
}

Worker::Worker(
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
        UnitType::worker,
        is_player
    ),
    carried_resources(carry_capacity),
    current_task(WorkerTaskType::none),
    task_target{ 0, 0 },
    task_progress(0),
    required_progress(0),
    task_generation(0)
{
}

std::shared_ptr<Unit> Worker::clone() const
{
    return std::make_shared<Worker>(*this);
}

ResourceStorage& Worker::get_storage()
{
    return carried_resources;
}

const ResourceStorage& Worker::get_storage() const
{
    return carried_resources;
}

bool Worker::is_player_owner() const
{
    return is_player_unit();
}

void Worker::execute_action(ICombatTarget& target)
{
    // Workers do not perform combat actions.
    (void)target;
}

WorkerTaskType Worker::get_current_task() const
{
    return current_task;
}

COORD Worker::get_task_target() const
{
    return task_target;
}

int Worker::get_task_progress() const
{
    return task_progress;
}

int Worker::get_required_progress() const
{
    return required_progress;
}

std::uint64_t Worker::get_task_generation() const
{
    return task_generation;
}

bool Worker::is_busy() const
{
    return current_task != WorkerTaskType::none;
}

bool Worker::has_free_capacity() const
{
    return carried_resources.get_free_capacity() > 0;
}

int Worker::get_carried_amount(ResourceType type) const
{
    return carried_resources.get_amount(type);
}

int Worker::get_total_carried_amount() const
{
    return carried_resources.get_total_amount();
}

int Worker::get_free_carry_capacity() const
{
    return carried_resources.get_free_capacity();
}

bool Worker::start_gathering(
    ResourceType resource,
    COORD target
)
{
    if (resource != ResourceType::wood &&
        resource != ResourceType::stone)
    {
        return false;
    }

    if (!is_alive() || is_busy() || !has_free_capacity() ||
        target.X < 0 || target.Y < 0)
    {
        return false;
    }

    current_task = resource == ResourceType::wood
        ? WorkerTaskType::gathering_wood
        : WorkerTaskType::gathering_stone;
    ++task_generation;
    task_target = target;
    task_progress = 0;
    required_progress = 0;
    return true;
}

bool Worker::start_building(COORD target)
{
    if (!is_alive() || is_busy() || target.X < 0 || target.Y < 0)
    {
        return false;
    }

    current_task = WorkerTaskType::building;
    ++task_generation;
    task_target = target;
    task_progress = 0;
    required_progress = 0;
    return true;
}

bool Worker::start_upgrading(COORD target, int work_required)
{
    return start_task(
        WorkerTaskType::upgrading,
        target,
        work_required
    );
}

bool Worker::start_task(
    WorkerTaskType task,
    COORD target,
    int work_required
)
{
    if (!is_alive() ||
        is_busy() ||
        work_required <= 0 ||
        target.X < 0 ||
        target.Y < 0 ||
        task == WorkerTaskType::none)
    {
        return false;
    }

    current_task = task;
    ++task_generation;
    task_target = target;
    task_progress = 0;
    required_progress = work_required;

    return true;
}

bool Worker::advance_task_progress(int work_amount)
{
    if (!is_alive() ||
        !is_busy() ||
        work_amount <= 0 ||
        task_progress >= required_progress)
    {
        return false;
    }

    const int remaining_progress =
        required_progress - task_progress;

    if (work_amount >= remaining_progress)
    {
        task_progress = required_progress;
    }
    else
    {
        task_progress += work_amount;
    }

    return task_progress >= required_progress;
}

bool Worker::finish_task()
{
    if (!is_busy() || (current_task != WorkerTaskType::building &&
        task_progress < required_progress))
    {
        return false;
    }

    if (is_gathering_task(current_task))
    {
        std::shared_ptr<Worker> self =
            weak_from_this().lock();

        if (self != nullptr)
        {
            std::shared_ptr<IResourceContainer> source =
                std::static_pointer_cast<IResourceContainer>(self);

            GameEvent event(
                EventType::gathering_completed,
                is_player_unit(),
                get_position(),
                source,
                get_object_id() > 0
                    ? std::optional<int>(get_object_id())
                    : std::nullopt
            );

            mediator.notify(event);
        }
    }

    current_task = WorkerTaskType::none;
    ++task_generation;
    task_progress = 0;
    required_progress = 0;
    task_target = COORD{ 0, 0 };

    return true;
}

bool Worker::cancel_task()
{
    if (!is_busy())
    {
        return false;
    }

    if (is_gathering_task(current_task))
    {
        std::shared_ptr<Worker> self =
            weak_from_this().lock();

        if (self != nullptr)
        {
            std::shared_ptr<IResourceContainer> source =
                std::static_pointer_cast<IResourceContainer>(self);

            GameEvent event(
                EventType::gathering_cancelled,
                is_player_unit(),
                get_position(),
                source,
                get_object_id() > 0
                    ? std::optional<int>(get_object_id())
                    : std::nullopt
            );

            mediator.notify(event);
        }
    }

    current_task = WorkerTaskType::none;
    ++task_generation;
    task_progress = 0;
    required_progress = 0;
    task_target = COORD{ 0, 0 };

    return true;
}

int Worker::collect_resource(ResourceType resource, int amount)
{
    if (!is_alive() ||
        (current_task != WorkerTaskType::gathering_wood &&
            current_task != WorkerTaskType::gathering_stone))
    {
        return 0;
    }

    if ((resource == ResourceType::wood &&
        current_task != WorkerTaskType::gathering_wood) ||
        (resource == ResourceType::stone &&
            current_task != WorkerTaskType::gathering_stone))
    {
        return 0;
    }

    const int collected = carried_resources.add_resource(resource, amount);
    if (collected > 0 && is_gathering_task(current_task))
    {
        const long long new_progress =
            static_cast<long long>(task_progress) + collected;
        task_progress = static_cast<int>((std::min)(
            new_progress,
            static_cast<long long>((std::numeric_limits<int>::max)())));
    }
    return collected;
}

int Worker::transfer_resources_to(ResourceStorage& destination)
{
    if (&destination == &carried_resources)
    {
        return 0;
    }

    int transferred_amount = 0;

    transferred_amount += carried_resources.transfer_to(
        destination,
        ResourceType::wood,
        carried_resources.get_amount(ResourceType::wood)
    );

    transferred_amount += carried_resources.transfer_to(
        destination,
        ResourceType::stone,
        carried_resources.get_amount(ResourceType::stone)
    );

    return transferred_amount;
}
