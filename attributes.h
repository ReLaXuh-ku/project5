#pragma once

#include <limits>
#include <algorithm>

class Health
{
private:
    friend class Game;
    int current_value;
    int maximum_value;

    static int safe_add(int first, int second)
    {
        const long long result =
            static_cast<long long>(first) + second;

        if (result > std::numeric_limits<int>::max())
        {
            return std::numeric_limits<int>::max();
        }

        if (result < 0)
        {
            return 0;
        }

        return static_cast<int>(result);
    }

public:
    explicit Health(int start_value)
        : current_value(start_value > 0 ? start_value : 0),
          maximum_value(start_value > 0 ? start_value : 0)
    {
    }

    int get_health() const
    {
        return current_value;
    }

    int get_max_health() const
    {
        return maximum_value;
    }

    void decrease(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        current_value =
            amount >= current_value ? 0 : current_value - amount;
    }

    void increase(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        current_value = (std::min)(
            safe_add(current_value, amount),
            maximum_value
        );
    }

    void increase_maximum(int amount, bool restore_added_health = true)
    {
        if (amount <= 0)
        {
            return;
        }

        maximum_value = safe_add(maximum_value, amount);

        if (restore_added_health)
        {
            current_value = (std::min)(
                safe_add(current_value, amount),
                maximum_value
            );
        }
    }

    bool is_zero() const
    {
        return current_value == 0;
    }
};

class Armor
{
private:
    friend class Game;
    int value;

public:
    explicit Armor(int start_value)
        : value(start_value > 0 ? start_value : 0)
    {
    }

    int get_armor() const
    {
        return value;
    }

    void increase_armor(int amount)
    {
        if (amount > 0)
        {
            value = (std::min)(
                value > std::numeric_limits<int>::max() - amount
                    ? std::numeric_limits<int>::max()
                    : value + amount,
                std::numeric_limits<int>::max()
            );
        }
    }

    int reduce_damage(int damage) const
    {
        if (damage <= 0)
        {
            return 0;
        }

        return damage > value ? damage - value : 0;
    }
};

class Attack
{
private:
    friend class Game;
    int value;

public:
    explicit Attack(int damage)
        : value(damage > 0 ? damage : 0)
    {
    }

    int get_damage() const
    {
        return value;
    }

    void increase_damage(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        value = amount > std::numeric_limits<int>::max() - value
            ? std::numeric_limits<int>::max()
            : value + amount;
    }

    int calculate_damage(const Armor& target_armor) const
    {
        return target_armor.reduce_damage(value);
    }

    int calculate_damage(int target_armor) const
    {
        if (value <= 0 || target_armor >= value)
        {
            return 0;
        }

        return value - (target_armor > 0 ? target_armor : 0);
    }
};

class AttackRange
{
private:
    friend class Game;
    int value;

public:
    explicit AttackRange(int start_range)
        : value(start_range > 0 ? start_range : 1)
    {
    }

    int get_range() const
    {
        return value;
    }

    void increase_range(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        value = amount > std::numeric_limits<int>::max() - value
            ? std::numeric_limits<int>::max()
            : value + amount;
    }
};

class Speed
{
private:
    friend class Game;
    int value;

public:
    explicit Speed(int start_speed)
        : value(start_speed > 0 ? start_speed : 1)
    {
    }

    int get_speed() const
    {
        return value;
    }

    void increase_speed(int amount)
    {
        if (amount <= 0)
        {
            return;
        }

        value = amount > std::numeric_limits<int>::max() - value
            ? std::numeric_limits<int>::max()
            : value + amount;
    }
};
