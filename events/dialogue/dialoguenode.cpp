#include "dialoguenode.h"
#include "../../entity/player.h"

bool DialogueChoice::isAvailable(const PlayerStats& stats) const {
    // 检查所有需求条件
    for (auto it = requirements.begin(); it != requirements.end(); ++it) {
        const QString& attr = it.key();
        int requiredValue = it.value();
        
        // 根据属性名检查
        if (attr == "mastery" && stats.mastery < requiredValue) {
            return false;
        }
        else if (attr == "strength" && stats.strength < requiredValue) {
            return false;
        }
        else if (attr == "spirit" && stats.spirit < requiredValue) {
            return false;
        }
        else if (attr == "mood" && stats.mood < requiredValue) {
            return false;
        }
        else if (attr == "grade" && stats.grade < requiredValue) {
            return false;
        }
    }
    
    return true;
}

