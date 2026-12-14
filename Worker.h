#pragma once

#include <memory>
#include <cstdint>

#include "Unit.h"
#include "ResourceStorage.h"
#include "WorkerTaskType.h"
#include "IResourceContainer.h"

class Worker :
    public Unit,
    public IResourceContainer,
    public std::enable_shared_from_this<Worker>
{
private:
    friend class Game;
    static constexpr int carry_capacity = 100;

    ResourceStorage carried_resources;

    WorkerTaskType current_task;
    COORD task_target;

    int task_progress;
    int required_progress;
    std::uint64_t task_generation;

    bool start_task(
        WorkerTaskType task,
        COORD target,
        int work_required
    );

public:
    Worker(
        GameMediator& mediator,
        COORD position,
        int health,
        int armor,
        int attack,
        int range,
        int speed,
        bool is_player
    );

    std::shared_ptr<Unit> clone() const override;

    ResourceStorage& get_storage() override;
    const ResourceStorage& get_storage() const override;

    bool is_player_owner() const override;

    void execute_action(ICombatTarget& target) override;

    WorkerTaskType get_current_task() const;
    COORD get_task_target() const;

    int get_task_progress() const;
    int get_required_progress() const;
    std::uint64_t get_task_generation() const;

    bool is_busy() const;
    bool has_free_capacity() const;

    int get_carried_amount(ResourceType type) const;
    int get_total_carried_amount() const;
    int get_free_carry_capacity() const;

    bool start_gathering(
        ResourceType resource,
        COORD target
    );

    bool start_building(COORD target);

    bool start_upgrading(
        COORD target,
        int work_required
    );

    bool advance_task_progress(int work_amount);
    bool finish_task();
    bool cancel_task();

    int collect_resource(ResourceType resource, int amount);

    int transfer_resources_to(ResourceStorage& destination);
};
