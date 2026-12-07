#pragma once

struct Health{
    static constexpr int MaxHearts = 5;
    static constexpr int HpPerHeart = 100;

    int hearts = MaxHearts;
    int hp = HpPerHeart;
    // Small damage drains the current heart. Returns true if that heart was lost.
    bool Damage(int amount){
        if(IsDead() || amount <= 0){
            return false;
        }
        hp -= amount;
        if(hp <= 0){
            LoseHeart();
            return true;
        }
        return false;
    }
    // Lethal events (spikes, pits) remove the whole current heart. The next heart starts at full HP.
    void LoseHeart(){
        if(hearts > 0){
            hearts--;
        }
        hp = HpPerHeart;
    }

    void Reset(){
        hearts = MaxHearts;
        hp = HpPerHeart;
    }

    bool IsDead() const {
        return hearts <= 0;
    }
};