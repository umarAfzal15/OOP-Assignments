#include <iostream>
#include <string>
using namespace std;

enum HeroKind { MAGNUS, ENIGMA, LINA, DAZZLE, SVEN, TIDE };
enum DamageKind { PHYSICAL, MAGICAL, PURE };
enum ActionKind { MOVE, ATTACK, SPELL1, SPELL2, USE_ITEM };
enum ItemKind { BLACK_KING_BAR, MAGIC_WAND, BARRIER, BLINK };
enum AbilitySlot { FIRST_ABILITY = 1, SECOND_ABILITY = 2 };

struct Command {
    int round;
    int actorId;
    ActionKind kind;
    int targetId;
    int arg;
    int position;
};

enum EventKind {
    EVT_SHOCKWAVE,
    EVT_MALEFICE,
    EVT_BLACK_HOLE,
    EVT_DRAGON_SLAVE,
    EVT_STORM_HAMMER
};

struct BattleEvent {
    int dueRound;
    EventKind kind;
    int sourceId;
    int sourceTeam;
    int targetId;
    int position;
    int pulseIndex;
};

class Battle;
class Inventory;

// 1. INVENTORY

class Inventory {
private:
    struct ItemSlot {
        ItemKind kind;
        int readyAt;
        int charges;
    };

    ItemSlot* items;
    int itemCount;
    int itemCapacity;

    friend class Battle;
    Inventory& operator=(const Inventory&);

public:
    Inventory() {
        items = nullptr;
        itemCount = 0;
        itemCapacity = 0;
    }

    Inventory(const Inventory& other) {
        itemCount = other.itemCount;
        itemCapacity = other.itemCapacity;
        if (itemCapacity == 0) {
            items = nullptr;
        }
        else {
            items = new ItemSlot[itemCapacity];
            for (int i = 0; i < itemCount; i++) {
                items[i] = other.items[i];
            }
        }
    }

    ~Inventory() {
        delete[] items;
    }

    int count() const { return itemCount; }
    int capacity() const { return itemCapacity; }

    bool add(ItemKind kind) {
        if (kind != BLACK_KING_BAR && kind != MAGIC_WAND &&
            kind != BARRIER && kind != BLINK) {
            return false;
        }
        if (itemCount >= 2) {
            return false;
        }
        for (int i = 0; i < itemCount; i++) {
            if (items[i].kind == kind) {
                return false;
            }
        }

        if (itemCapacity == 0) {
            itemCapacity = 2;
            items = new ItemSlot[itemCapacity];
        }

        items[itemCount].kind = kind;
        items[itemCount].readyAt = 1;
        items[itemCount].charges = (kind == MAGIC_WAND) ? 1 : -1;
        itemCount++;
        return true;
    }

    ItemKind kindAt(int index) const {
        return items[index].kind;
    }

    int readyAt(int index) const {
        if (index < 0 || index >= itemCount) return -1;
        return items[index].readyAt;
    }

    int chargesAt(int index) const {
        if (index < 0 || index >= itemCount) return -1;
        return items[index].charges;
    }
};

// 2. HERO (Base Class)

class Hero {
private:
    int id;
    string name;
    HeroKind kind;
    bool valid;

    int hp;
    int maxHp;
    int mana;
    int maxMana;
    int baseAttack;
    int baseArmor;

    int spell1Ready;
    int spell2Ready;
    int nextActionRound;

    int stunExpiry;
    int immunityExpiry;
    int graveExpiry;
    int strengthExpiry;
    int gushExpiry;

    int barrierAmount;
    int barrierExpiry;

    long long totalDamageDealt;
    long long totalHealingDone;
    int totalKills;

    Inventory inv;

    friend class Battle;
    Hero& operator=(const Hero&);

protected:
    // Shared state accessible by concrete derived hero spells
    int teamId;
    int position;
    bool channeling;

    int getHeroTeam(const Hero* h) const { return h->teamId; }
    void setHeroPosition(Hero* h, int pos) { h->position = pos; }

    Hero(int heroId, const string& heroName, int startPos,
        HeroKind heroKind, int mHp, int mMana, int atk, int arm) {
        id = heroId;
        name = heroName;
        kind = heroKind;
        teamId = -1;

        if (heroId < 1 || heroId > 1000000 || startPos < 0 || startPos > 9 || heroName.empty()) {
            valid = false;
            position = 0;
            hp = 0;
            maxHp = 0;
            mana = 0;
            maxMana = 0;
            baseAttack = 0;
            baseArmor = 0;
        }
        else {
            valid = true;
            position = startPos;
            hp = mHp;
            maxHp = mHp;
            mana = mMana;
            maxMana = mMana;
            baseAttack = atk;
            baseArmor = arm;
        }

        spell1Ready = 1;
        spell2Ready = 1;
        nextActionRound = 1;

        stunExpiry = 0;
        immunityExpiry = 0;
        graveExpiry = 0;
        strengthExpiry = 0;
        gushExpiry = 0;

        barrierAmount = 0;
        barrierExpiry = 0;
        channeling = false;

        totalDamageDealt = 0;
        totalHealingDone = 0;
        totalKills = 0;
    }

    Hero(const Hero& other)
        : id(other.id),
        name(other.name),
        kind(other.kind),
        valid(other.valid),
        hp(other.hp),
        maxHp(other.maxHp),
        mana(other.mana),
        maxMana(other.maxMana),
        baseAttack(other.baseAttack),
        baseArmor(other.baseArmor),
        spell1Ready(other.spell1Ready),
        spell2Ready(other.spell2Ready),
        nextActionRound(other.nextActionRound),
        stunExpiry(other.stunExpiry),
        immunityExpiry(other.immunityExpiry),
        graveExpiry(other.graveExpiry),
        strengthExpiry(other.strengthExpiry),
        gushExpiry(other.gushExpiry),
        barrierAmount(other.barrierAmount),
        barrierExpiry(other.barrierExpiry),
        totalDamageDealt(other.totalDamageDealt),
        totalHealingDone(other.totalHealingDone),
        totalKills(other.totalKills),
        inv(other.inv),
        teamId(other.teamId),
        position(other.position),
        channeling(other.channeling) {
    }

    ~Hero() {}

public:
    bool isValid() const { return valid; }
    int getId() const { return id; }
    const string& getName() const { return name; }
    HeroKind getKind() const { return kind; }
    int getPosition() const { return position; }
    int getHP() const { return hp; }
    int getMana() const { return mana; }
    int getMaxHP() const { return maxHp; }
    int getMaxMana() const { return maxMana; }
    bool isAlive() const { return valid && hp > 0; }

    int readyAt(int slot) const {
        if (slot == 1) return spell1Ready;
        if (slot == 2) return spell2Ready;
        return -1;
    }

    const Inventory& inventory() const { return inv; }
    long long damageDealt() const { return totalDamageDealt; }
    long long healingDone() const { return totalHealingDone; }
    int kills() const { return totalKills; }
};

// 3. SIX CONCRETE HEROES

class Magnus : public Hero {
public:
    Magnus(int id, const string& name, int position)
        : Hero(id, name, position, MAGNUS, 700, 400, 60, 12) {
    }
    Magnus(const Magnus& other) = default;
    ~Magnus() = default;

private:
    friend class Battle;
    void castFirst(Battle& battle, Hero& target);
    void castSecond(Battle& battle, Hero& target);
    Magnus& operator=(const Magnus&);
};

class Enigma : public Hero {
public:
    Enigma(int id, const string& name, int position)
        : Hero(id, name, position, ENIGMA, 600, 500, 40, 8) {
    }
    Enigma(const Enigma& other) = default;
    ~Enigma() = default;

private:
    friend class Battle;
    void castFirst(Battle& battle, Hero& target);
    void castSecond(Battle& battle, Hero& target);
    Enigma& operator=(const Enigma&);
};

class Lina : public Hero {
public:
    Lina(int id, const string& name, int position)
        : Hero(id, name, position, LINA, 520, 500, 50, 6) {
    }
    Lina(const Lina& other) = default;
    ~Lina() = default;

private:
    friend class Battle;
    void castFirst(Battle& battle, Hero& target);
    void castSecond(Battle& battle, Hero& target);
    Lina& operator=(const Lina&);
};

class Dazzle : public Hero {
public:
    Dazzle(int id, const string& name, int position)
        : Hero(id, name, position, DAZZLE, 560, 480, 35, 8) {
    }
    Dazzle(const Dazzle& other) = default;
    ~Dazzle() = default;

private:
    friend class Battle;
    void castFirst(Battle& battle, Hero& target);
    void castSecond(Battle& battle, Hero& target);
    Dazzle& operator=(const Dazzle&);
};

class Sven : public Hero {
public:
    Sven(int id, const string& name, int position)
        : Hero(id, name, position, SVEN, 800, 300, 75, 16) {
    }
    Sven(const Sven& other) = default;
    ~Sven() = default;

private:
    friend class Battle;
    void castFirst(Battle& battle, Hero& target);
    void castSecond(Battle& battle, Hero& target);
    Sven& operator=(const Sven&);
};

class Tidehunter : public Hero {
public:
    Tidehunter(int id, const string& name, int position)
        : Hero(id, name, position, TIDE, 900, 350, 50, 20) {
    }
    Tidehunter(const Tidehunter& other) = default;
    ~Tidehunter() = default;

private:
    friend class Battle;
    void castFirst(Battle& battle, Hero& target);
    void castSecond(Battle& battle, Hero& target);
    Tidehunter& operator=(const Tidehunter&);
};

// 4. TEAM

class Team {
private:
    int id;
    Hero* members[3];
    int memberCount;

    friend class Battle;
    Team& operator=(const Team&);

public:
    explicit Team(int teamId) {
        id = teamId;
        memberCount = 0;
        for (int i = 0; i < 3; i++) {
            members[i] = nullptr;
        }
    }

    Team(const Team& other) = default;
    ~Team() = default;

    int getId() const { return id; }
    int count() const { return memberCount; }

    const Hero* member(int index) const {
        if (index < 0 || index >= memberCount) return nullptr;
        return members[index];
    }
};

// 5. COMBOPLAN

class ComboPlan {
private:
    string name;
    Command* actions;
    int actionCount;
    int actionCapacity;

    ComboPlan& operator=(const ComboPlan&);

    bool appendCommand(const Command& cmd) {
        if (actionCount == actionCapacity) {
            int newCap = (actionCapacity == 0) ? 2 : actionCapacity * 2;
            Command* newArr = new Command[newCap];
            for (int i = 0; i < actionCount; i++) {
                newArr[i] = actions[i];
            }
            delete[] actions;
            actions = newArr;
            actionCapacity = newCap;
        }
        actions[actionCount] = cmd;
        actionCount++;
        return true;
    }

public:
    explicit ComboPlan(const string& planName) {
        name = planName;
        actions = nullptr;
        actionCount = 0;
        actionCapacity = 0;
    }

    ComboPlan(const ComboPlan& other) {
        name = other.name;
        actionCount = other.actionCount;
        actionCapacity = other.actionCapacity;
        if (actionCapacity == 0) {
            actions = nullptr;
        }
        else {
            actions = new Command[actionCapacity];
            for (int i = 0; i < actionCount; i++) {
                actions[i] = other.actions[i];
            }
        }
    }

    ~ComboPlan() {
        delete[] actions;
    }

    const string& getName() const { return name; }
    int count() const { return actionCount; }
    int capacity() const { return actionCapacity; }

    const Command* action(int index) const {
        if (index < 0 || index >= actionCount) return nullptr;
        return &actions[index];
    }

    bool cast(int round, int actorId, AbilitySlot slot, int targetId) {
        if (round < 1 || round > 10000) return false;
        if (actorId < 1 || actorId > 1000000) return false;
        if (slot != FIRST_ABILITY && slot != SECOND_ABILITY) return false;

        Command cmd;
        cmd.round = round;
        cmd.actorId = actorId;
        cmd.kind = (slot == FIRST_ABILITY) ? SPELL1 : SPELL2;
        cmd.targetId = targetId;
        cmd.arg = 0;
        cmd.position = 0;
        return appendCommand(cmd);
    }

    bool move(int round, int actorId, int destination) {
        if (round < 1 || round > 10000) return false;
        if (actorId < 1 || actorId > 1000000) return false;
        if (destination < 0 || destination > 9) return false;

        Command cmd;
        cmd.round = round;
        cmd.actorId = actorId;
        cmd.kind = MOVE;
        cmd.targetId = actorId;
        cmd.arg = 0;
        cmd.position = destination;
        return appendCommand(cmd);
    }

    bool attack(int round, int actorId, int targetId) {
        if (round < 1 || round > 10000) return false;
        if (actorId < 1 || actorId > 1000000) return false;

        Command cmd;
        cmd.round = round;
        cmd.actorId = actorId;
        cmd.kind = ATTACK;
        cmd.targetId = targetId;
        cmd.arg = 0;
        cmd.position = 0;
        return appendCommand(cmd);
    }

    bool useItem(int round, int actorId, int itemIndex, int destination = 0) {
        if (round < 1 || round > 10000) return false;
        if (actorId < 1 || actorId > 1000000) return false;
        if (itemIndex < 0 || itemIndex > 1) return false;
        if (destination < 0 || destination > 9) return false;

        Command cmd;
        cmd.round = round;
        cmd.actorId = actorId;
        cmd.kind = USE_ITEM;
        cmd.targetId = actorId;
        cmd.arg = itemIndex;
        cmd.position = destination;
        return appendCommand(cmd);
    }
};

// 6. BATTLE
class Battle {
private:
    Team teams[2];
    Hero* heroes[6];
    int totalHeroes;

    Command* commands;
    int commandCount;
    int commandCapacity;

    BattleEvent* events;
    int eventCount;
    int eventCapacity;

    int currentRound;
    bool setupLocked;

    friend class Magnus;
    friend class Enigma;
    friend class Lina;
    friend class Dazzle;
    friend class Sven;
    friend class Tidehunter;

    Battle& operator=(const Battle&);

    static int dist(int posA, int posB) {
        return (posA > posB) ? (posA - posB) : (posB - posA);
    }

    static void deleteConcreteHero(Hero* h) {
        if (h == nullptr) return;
        switch (h->getKind()) {
        case MAGNUS: delete static_cast<Magnus*>(h); break;
        case ENIGMA: delete static_cast<Enigma*>(h); break;
        case LINA:   delete static_cast<Lina*>(h);   break;
        case DAZZLE: delete static_cast<Dazzle*>(h); break;
        case SVEN:   delete static_cast<Sven*>(h);   break;
        case TIDE:   delete static_cast<Tidehunter*>(h); break;
        }
    }

    static Hero* cloneConcreteHero(const Hero* h) {
        if (h == nullptr) return nullptr;
        switch (h->getKind()) {
        case MAGNUS: return new Magnus(*static_cast<const Magnus*>(h));
        case ENIGMA: return new Enigma(*static_cast<const Enigma*>(h));
        case LINA:   return new Lina(*static_cast<const Lina*>(h));
        case DAZZLE: return new Dazzle(*static_cast<const Dazzle*>(h));
        case SVEN:   return new Sven(*static_cast<const Sven*>(h));
        case TIDE:   return new Tidehunter(*static_cast<const Tidehunter*>(h));
        }
        return nullptr;
    }

    Hero* getHeroMutable(int id) {
        for (int i = 0; i < totalHeroes; i++) {
            if (heroes[i]->getId() == id) return heroes[i];
        }
        return nullptr;
    }

    bool registerHeroCopy(Hero* copy, int teamId) {
        if (copy == nullptr || !copy->isValid()) {
            deleteConcreteHero(copy);
            return false;
        }
        if (setupLocked || (teamId != 0 && teamId != 1)) {
            deleteConcreteHero(copy);
            return false;
        }
        if (totalHeroes >= 6 || teams[teamId].memberCount >= 3) {
            deleteConcreteHero(copy);
            return false;
        }
        if (getHeroMutable(copy->getId()) != nullptr) {
            deleteConcreteHero(copy);
            return false;
        }

        copy->teamId = teamId;
        heroes[totalHeroes++] = copy;
        teams[teamId].members[teams[teamId].memberCount++] = copy;
        return true;
    }

    void pushCommand(const Command& cmd) {
        if (commandCount == commandCapacity) {
            int newCap = (commandCapacity == 0) ? 2 : commandCapacity * 2;
            Command* newArr = new Command[newCap];
            for (int i = 0; i < commandCount; i++) {
                newArr[i] = commands[i];
            }
            delete[] commands;
            commands = newArr;
            commandCapacity = newCap;
        }
        commands[commandCount++] = cmd;
    }

    void addEvent(int dueRound, EventKind kind, int sourceId, int sourceTeam,
        int targetId, int position, int pulseIndex = 0) {
        if (eventCount == eventCapacity) {
            int newCap = (eventCapacity == 0) ? 2 : eventCapacity * 2;
            BattleEvent* newArr = new BattleEvent[newCap];
            for (int i = 0; i < eventCount; i++) {
                newArr[i] = events[i];
            }
            delete[] events;
            events = newArr;
            eventCapacity = newCap;
        }
        BattleEvent ev;
        ev.dueRound = dueRound;
        ev.kind = kind;
        ev.sourceId = sourceId;
        ev.sourceTeam = sourceTeam;
        ev.targetId = targetId;
        ev.position = position;
        ev.pulseIndex = pulseIndex;
        events[eventCount++] = ev;
    }

    bool hasStun(const Hero* h) const { return h->stunExpiry > currentRound; }
    bool hasImmunity(const Hero* h) const { return h->immunityExpiry > currentRound; }
    bool hasGrave(const Hero* h) const { return h->graveExpiry > currentRound; }
    bool hasStrength(const Hero* h) const { return h->strengthExpiry > currentRound; }
    bool hasGush(const Hero* h) const { return h->gushExpiry > currentRound; }
    bool hasBarrier(const Hero* h) const {
        return h->barrierAmount > 0 && h->barrierExpiry > currentRound;
    }

    void applyStun(Hero* target, int duration) {
        if (target == nullptr || !target->isAlive()) return;
        if (hasImmunity(target)) return;
        int newExpiry = currentRound + duration;
        if (newExpiry > target->stunExpiry) {
            target->stunExpiry = newExpiry;
        }
        target->channeling = false;
    }

    void applyGush(Hero* target, int duration) {
        if (target == nullptr || !target->isAlive()) return;
        if (hasImmunity(target)) return;
        int newExpiry = currentRound + duration;
        if (newExpiry > target->gushExpiry) {
            target->gushExpiry = newExpiry;
        }
    }

    void applyGrave(Hero* target, int duration) {
        if (target == nullptr || !target->isAlive()) return;
        int newExpiry = currentRound + duration;
        if (newExpiry > target->graveExpiry) {
            target->graveExpiry = newExpiry;
        }
    }

    void applyStrength(Hero* target, int duration) {
        if (target == nullptr || !target->isAlive()) return;
        int newExpiry = currentRound + duration;
        if (newExpiry > target->strengthExpiry) {
            target->strengthExpiry = newExpiry;
        }
    }

    void applyImmunity(Hero* target, int duration) {
        if (target == nullptr || !target->isAlive()) return;
        int newExpiry = currentRound + duration;
        if (newExpiry > target->immunityExpiry) {
            target->immunityExpiry = newExpiry;
        }
    }

    void applyBarrier(Hero* target, int duration) {
        if (target == nullptr || !target->isAlive()) return;
        target->barrierAmount = 100;
        int newExpiry = currentRound + duration;
        if (newExpiry > target->barrierExpiry) {
            target->barrierExpiry = newExpiry;
        }
    }

    void dealDamage(Hero* source, Hero* target, int rawDamage, DamageKind kind) {
        if (target == nullptr || !target->isAlive()) return;

        int dmg = rawDamage;
        if (kind == PHYSICAL) {
            int armor = target->baseArmor;
            if (hasGush(target)) {
                armor -= 10;
                if (armor < 0) armor = 0;
            }
            dmg = rawDamage - armor;
            if (dmg < 0) dmg = 0;
        }
        else if (kind == MAGICAL) {
            if (hasImmunity(target)) {
                dmg = 0;
            }
            else {
                dmg = (rawDamage * 75) / 100;
            }
        }

        if (dmg > 0 && hasBarrier(target)) {
            if (target->barrierAmount >= dmg) {
                target->barrierAmount -= dmg;
                dmg = 0;
            }
            else {
                dmg -= target->barrierAmount;
                target->barrierAmount = 0;
            }
            if (target->barrierAmount == 0) {
                target->barrierExpiry = 0;
            }
        }

        if (dmg <= 0) return;

        int maxRemovable = target->hp;
        if (hasGrave(target)) {
            maxRemovable = (target->hp > 1) ? (target->hp - 1) : 0;
        }

        int actualLoss = (dmg > maxRemovable) ? maxRemovable : dmg;
        target->hp -= actualLoss;

        if (source != nullptr) {
            source->totalDamageDealt += actualLoss;
        }

        if (target->hp == 0) {
            if (source != nullptr) {
                source->totalKills++;
            }
            target->stunExpiry = 0;
            target->immunityExpiry = 0;
            target->graveExpiry = 0;
            target->strengthExpiry = 0;
            target->gushExpiry = 0;
            target->barrierAmount = 0;
            target->barrierExpiry = 0;
            target->channeling = false;
        }
    }

    void healHero(Hero* source, Hero* target, int amount) {
        if (target == nullptr || !target->isAlive() || amount <= 0) return;
        int missing = target->maxHp - target->hp;
        int actualHeal = (amount > missing) ? missing : amount;
        target->hp += actualHeal;
        if (source != nullptr) {
            source->totalHealingDone += actualHeal;
        }
    }

    void restoreMana(Hero* target, int amount) {
        if (target == nullptr || !target->isAlive() || amount <= 0) return;
        target->mana += amount;
        if (target->mana > target->maxMana) {
            target->mana = target->maxMana;
        }
    }

    void processStartPhase() {
        for (int i = 0; i < totalHeroes; i++) {
            Hero* h = heroes[i];
            if (h->stunExpiry <= currentRound) h->stunExpiry = 0;
            if (h->immunityExpiry <= currentRound) h->immunityExpiry = 0;
            if (h->graveExpiry <= currentRound) h->graveExpiry = 0;
            if (h->strengthExpiry <= currentRound) h->strengthExpiry = 0;
            if (h->gushExpiry <= currentRound) h->gushExpiry = 0;
            if (h->barrierExpiry <= currentRound || h->barrierAmount <= 0) {
                h->barrierAmount = 0;
                h->barrierExpiry = 0;
            }
        }

        int writeIdx = 0;
        for (int i = 0; i < eventCount; i++) {
            BattleEvent ev = events[i];
            if (ev.dueRound != currentRound) {
                events[writeIdx++] = ev;
                continue;
            }

            Hero* src = getHeroMutable(ev.sourceId);

            if (ev.kind == EVT_SHOCKWAVE) {
                Hero* tgt = getHeroMutable(ev.targetId);
                if (tgt != nullptr && tgt->isAlive()) {
                    dealDamage(src, tgt, 120, MAGICAL);
                }
            }
            else if (ev.kind == EVT_STORM_HAMMER) {
                Hero* tgt = getHeroMutable(ev.targetId);
                if (tgt != nullptr && tgt->isAlive()) {
                    dealDamage(src, tgt, 80, MAGICAL);
                    applyStun(tgt, 2);
                }
            }
            else if (ev.kind == EVT_MALEFICE) {
                Hero* tgt = getHeroMutable(ev.targetId);
                if (tgt != nullptr && tgt->isAlive()) {
                    dealDamage(src, tgt, 30, MAGICAL);
                    applyStun(tgt, 1);
                }
            }
            else if (ev.kind == EVT_DRAGON_SLAVE) {
                for (int hIdx = 0; hIdx < totalHeroes; hIdx++) {
                    Hero* cand = heroes[hIdx];
                    if (cand->isAlive() && cand->teamId != ev.sourceTeam &&
                        dist(cand->position, ev.position) <= 1) {
                        dealDamage(src, cand, 100, MAGICAL);
                    }
                }
            }
            else if (ev.kind == EVT_BLACK_HOLE) {
                if (src != nullptr && src->isAlive() && src->channeling) {
                    for (int hIdx = 0; hIdx < totalHeroes; hIdx++) {
                        Hero* cand = heroes[hIdx];
                        if (cand->isAlive() && cand->teamId != ev.sourceTeam &&
                            dist(cand->position, ev.position) <= 2) {
                            dealDamage(src, cand, 60, MAGICAL);
                            applyStun(cand, 1);
                        }
                    }
                    if (ev.pulseIndex == 3) {
                        src->channeling = false;
                    }
                }
            }
        }
        eventCount = writeIdx;
    }

    bool executeCommand(const Command& cmd) {
        Hero* actor = getHeroMutable(cmd.actorId);
        if (actor == nullptr || !actor->isAlive()) return false;
        if (hasStun(actor) || actor->channeling) return false;
        if (actor->nextActionRound > currentRound) return false;

        if (cmd.kind == MOVE) {
            if (cmd.position < 0 || cmd.position > 9) return false;
            if (dist(actor->position, cmd.position) > 2) return false;
            actor->position = cmd.position;
            actor->nextActionRound = currentRound + 1;
            return true;
        }

        if (cmd.kind == ATTACK) {
            Hero* target = getHeroMutable(cmd.targetId);
            if (target == nullptr || !target->isAlive()) return false;
            if (target->teamId == actor->teamId) return false;
            if (dist(actor->position, target->position) > 1) return false;

            int rawDmg = actor->baseAttack;
            if (actor->getKind() == SVEN && hasStrength(actor)) {
                rawDmg += 60;
            }
            dealDamage(actor, target, rawDmg, PHYSICAL);
            actor->nextActionRound = currentRound + 1;
            return true;
        }

        if (cmd.kind == USE_ITEM) {
            int slot = cmd.arg;
            if (slot < 0 || slot >= actor->inv.itemCount) return false;
            Inventory::ItemSlot& item = actor->inv.items[slot];

            if (currentRound < item.readyAt) return false;
            if (item.kind == MAGIC_WAND && item.charges <= 0) return false;

            if (item.kind == BLACK_KING_BAR) {
                applyImmunity(actor, 2);
                item.readyAt = currentRound + 6;
            }
            else if (item.kind == MAGIC_WAND) {
                healHero(actor, actor, 80);
                restoreMana(actor, 60);
                item.charges = 0;
                item.readyAt = currentRound;
            }
            else if (item.kind == BARRIER) {
                applyBarrier(actor, 3);
                item.readyAt = currentRound + 5;
            }
            else if (item.kind == BLINK) {
                if (cmd.position < 0 || cmd.position > 9) return false;
                if (dist(actor->position, cmd.position) > 3) return false;
                actor->position = cmd.position;
                item.readyAt = currentRound + 4;
            }
            actor->nextActionRound = currentRound + 1;
            return true;
        }

        if (cmd.kind == SPELL1 || cmd.kind == SPELL2) {
            bool isFirst = (cmd.kind == SPELL1);
            int readyRound = isFirst ? actor->spell1Ready : actor->spell2Ready;
            if (currentRound < readyRound) return false;

            Hero* target = getHeroMutable(cmd.targetId);
            if (target == nullptr || !target->isAlive()) return false;

            int manaCost = 0;
            int cooldown = 0;
            bool isSelfSpell = false;
            bool isAllySpell = false;
            int maxRange = 0;

            HeroKind k = actor->getKind();
            if (k == MAGNUS) {
                if (isFirst) { manaCost = 70; cooldown = 4; maxRange = 4; }
                else { manaCost = 120; cooldown = 7; isSelfSpell = true; }
            }
            else if (k == ENIGMA) {
                if (isFirst) { manaCost = 90; cooldown = 5; maxRange = 4; }
                else { manaCost = 150; cooldown = 8; isSelfSpell = true; }
            }
            else if (k == LINA) {
                if (isFirst) { manaCost = 90; cooldown = 4; maxRange = 4; }
                else { manaCost = 160; cooldown = 7; maxRange = 3; }
            }
            else if (k == DAZZLE) {
                if (isFirst) { manaCost = 80; cooldown = 4; isAllySpell = true; maxRange = 3; }
                else { manaCost = 100; cooldown = 6; isAllySpell = true; maxRange = 3; }
            }
            else if (k == SVEN) {
                if (isFirst) { manaCost = 80; cooldown = 4; maxRange = 3; }
                else { manaCost = 100; cooldown = 6; isSelfSpell = true; }
            }
            else if (k == TIDE) {
                if (isFirst) { manaCost = 70; cooldown = 4; maxRange = 4; }
                else { manaCost = 140; cooldown = 7; isSelfSpell = true; }
            }

            if (actor->mana < manaCost) return false;

            if (isSelfSpell) {
                if (target->getId() != actor->getId()) return false;
            }
            else if (isAllySpell) {
                if (target->teamId != actor->teamId) return false;
                if (dist(actor->position, target->position) > maxRange) return false;
            }
            else {
                if (target->teamId == actor->teamId) return false;
                if (dist(actor->position, target->position) > maxRange) return false;
            }

            actor->mana -= manaCost;
            if (isFirst) actor->spell1Ready = currentRound + cooldown;
            else         actor->spell2Ready = currentRound + cooldown;
            actor->nextActionRound = currentRound + 1;

            switch (k) {
            case MAGNUS:
                if (isFirst) static_cast<Magnus*>(actor)->castFirst(*this, *target);
                else         static_cast<Magnus*>(actor)->castSecond(*this, *target);
                break;
            case ENIGMA:
                if (isFirst) static_cast<Enigma*>(actor)->castFirst(*this, *target);
                else         static_cast<Enigma*>(actor)->castSecond(*this, *target);
                break;
            case LINA:
                if (isFirst) static_cast<Lina*>(actor)->castFirst(*this, *target);
                else         static_cast<Lina*>(actor)->castSecond(*this, *target);
                break;
            case DAZZLE:
                if (isFirst) static_cast<Dazzle*>(actor)->castFirst(*this, *target);
                else         static_cast<Dazzle*>(actor)->castSecond(*this, *target);
                break;
            case SVEN:
                if (isFirst) static_cast<Sven*>(actor)->castFirst(*this, *target);
                else         static_cast<Sven*>(actor)->castSecond(*this, *target);
                break;
            case TIDE:
                if (isFirst) static_cast<Tidehunter*>(actor)->castFirst(*this, *target);
                else         static_cast<Tidehunter*>(actor)->castSecond(*this, *target);
                break;
            }
            return true;
        }

        return false;
    }

    void processActionsPhase() {
        int writeIdx = 0;
        for (int i = 0; i < commandCount; i++) {
            Command cmd = commands[i];
            if (cmd.round == currentRound) {
                executeCommand(cmd);
            }
            else {
                commands[writeIdx++] = cmd;
            }
        }
        commandCount = writeIdx;
    }

public:
    Battle() : teams{ Team(0), Team(1) } {
        for (int i = 0; i < 6; i++) heroes[i] = nullptr;
        totalHeroes = 0;

        commands = nullptr;
        commandCount = 0;
        commandCapacity = 0;

        events = nullptr;
        eventCount = 0;
        eventCapacity = 0;

        currentRound = 1;
        setupLocked = false;
    }

    Battle(const Battle& other) : teams{ Team(0), Team(1) } {
        for (int i = 0; i < 6; i++) heroes[i] = nullptr;
        totalHeroes = 0;

        for (int i = 0; i < other.totalHeroes; i++) {
            Hero* cloned = cloneConcreteHero(other.heroes[i]);
            heroes[totalHeroes++] = cloned;
            int tId = cloned->teamId;
            teams[tId].members[teams[tId].memberCount++] = cloned;
        }

        commandCount = other.commandCount;
        commandCapacity = other.commandCapacity;
        if (commandCapacity == 0) {
            commands = nullptr;
        }
        else {
            commands = new Command[commandCapacity];
            for (int i = 0; i < commandCount; i++) {
                commands[i] = other.commands[i];
            }
        }

        eventCount = other.eventCount;
        eventCapacity = other.eventCapacity;
        if (eventCapacity == 0) {
            events = nullptr;
        }
        else {
            events = new BattleEvent[eventCapacity];
            for (int i = 0; i < eventCount; i++) {
                events[i] = other.events[i];
            }
        }

        currentRound = other.currentRound;
        setupLocked = other.setupLocked;
    }

    ~Battle() {
        for (int i = 0; i < totalHeroes; i++) {
            deleteConcreteHero(heroes[i]);
        }
        delete[] commands;
        delete[] events;
    }

    bool addHero(const Magnus& hero, int teamId) {
        return registerHeroCopy(new Magnus(hero), teamId);
    }
    bool addHero(const Enigma& hero, int teamId) {
        return registerHeroCopy(new Enigma(hero), teamId);
    }
    bool addHero(const Lina& hero, int teamId) {
        return registerHeroCopy(new Lina(hero), teamId);
    }
    bool addHero(const Dazzle& hero, int teamId) {
        return registerHeroCopy(new Dazzle(hero), teamId);
    }
    bool addHero(const Sven& hero, int teamId) {
        return registerHeroCopy(new Sven(hero), teamId);
    }
    bool addHero(const Tidehunter& hero, int teamId) {
        return registerHeroCopy(new Tidehunter(hero), teamId);
    }

    bool giveItem(int heroId, ItemKind kind) {
        if (setupLocked) return false;
        Hero* h = getHeroMutable(heroId);
        if (h == nullptr) return false;
        return h->inv.add(kind);
    }

    const Hero* findHero(int id) const {
        for (int i = 0; i < totalHeroes; i++) {
            if (heroes[i]->getId() == id) return heroes[i];
        }
        return nullptr;
    }

    const Team* team(int id) const {
        if (id != 0 && id != 1) return nullptr;
        return &teams[id];
    }

    int heroCount() const { return totalHeroes; }
    int nextRound() const { return currentRound; }
    int pendingCommands() const { return commandCount; }
    int pendingEvents() const { return eventCount; }

    bool queue(const ComboPlan& plan) {
        int n = plan.count();
        for (int i = 0; i < n; i++) {
            const Command* cmd = plan.action(i);
            if (cmd == nullptr) return false;
            if (cmd->round < currentRound || cmd->round > 10000) return false;
            if (findHero(cmd->actorId) == nullptr) return false;
        }

        for (int i = 0; i < n; i++) {
            pushCommand(*plan.action(i));
        }
        return true;
    }

    bool advanceRound() {
        if (currentRound > 10000) return false;
        setupLocked = true;
        processStartPhase();
        processActionsPhase();
        currentRound++;
        return true;
    }

    void runThrough(int endRound) {
        if (endRound < currentRound) return;
        if (endRound > 10000) endRound = 10000;
        while (currentRound <= endRound) {
            if (!advanceRound()) break;
        }
    }

    bool run(const ComboPlan& plan) {
        if (!queue(plan)) return false;
        int maxRound = 0;
        for (int i = 0; i < plan.count(); i++) {
            if (plan.action(i)->round > maxRound) {
                maxRound = plan.action(i)->round;
            }
        }
        if (maxRound >= currentRound) {
            runThrough(maxRound);
        }
        return true;
    }

    void printState() const {
        cout << "BATTLE " << currentRound << "\n";
        for (int i = 0; i < totalHeroes; i++) {
            const Hero* h = heroes[i];
            cout << "HERO " << h->getId() << " "
                << h->teamId << " "
                << h->getHP() << " "
                << h->getMana() << " "
                << h->getPosition() << " "
                << h->damageDealt() << " "
                << h->healingDone() << " "
                << h->kills() << "\n";
        }
    }
};

// 7. CONCRETE SPELL IMPLEMENTATIONS
void Magnus::castFirst(Battle& battle, Hero& target) {
    battle.addEvent(battle.currentRound + 1, EVT_SHOCKWAVE,
        getId(), teamId, target.getId(), 0);
}

void Magnus::castSecond(Battle& battle, Hero&) {
    int center = getPosition();
    for (int i = 0; i < battle.totalHeroes; i++) {
        Hero* enemy = battle.heroes[i];
        if (enemy->isAlive() && getHeroTeam(enemy) != teamId &&
            Battle::dist(enemy->getPosition(), center) <= 2) {
            battle.dealDamage(this, enemy, 80, PURE);
            if (enemy->isAlive()) {
                bool wasImmune = battle.hasImmunity(enemy);
                battle.applyStun(enemy, 2);
                if (!wasImmune) {
                    setHeroPosition(enemy, center);
                }
            }
        }
    }
}

void Enigma::castFirst(Battle& battle, Hero& target) {
    battle.dealDamage(this, &target, 30, MAGICAL);
    battle.applyStun(&target, 1);

    battle.addEvent(battle.currentRound + 1, EVT_MALEFICE,
        getId(), teamId, target.getId(), 0);
    battle.addEvent(battle.currentRound + 2, EVT_MALEFICE,
        getId(), teamId, target.getId(), 0);
}

void Enigma::castSecond(Battle& battle, Hero&) {
    channeling = true;
    int center = getPosition();
    battle.addEvent(battle.currentRound + 1, EVT_BLACK_HOLE,
        getId(), teamId, 0, center, 1);
    battle.addEvent(battle.currentRound + 2, EVT_BLACK_HOLE,
        getId(), teamId, 0, center, 2);
    battle.addEvent(battle.currentRound + 3, EVT_BLACK_HOLE,
        getId(), teamId, 0, center, 3);
}

void Lina::castFirst(Battle& battle, Hero& target) {
    battle.addEvent(battle.currentRound + 1, EVT_DRAGON_SLAVE,
        getId(), teamId, 0, target.getPosition());
}

void Lina::castSecond(Battle& battle, Hero& target) {
    battle.dealDamage(this, &target, 220, MAGICAL);
}

void Dazzle::castFirst(Battle& battle, Hero& target) {
    battle.healHero(this, &target, 120);
}

void Dazzle::castSecond(Battle& battle, Hero& target) {
    battle.applyGrave(&target, 3);
}

void Sven::castFirst(Battle& battle, Hero& target) {
    battle.addEvent(battle.currentRound + 1, EVT_STORM_HAMMER,
        getId(), teamId, target.getId(), 0);
}

void Sven::castSecond(Battle& battle, Hero&) {
    battle.applyStrength(this, 3);
}

void Tidehunter::castFirst(Battle& battle, Hero& target) {
    battle.dealDamage(this, &target, 70, MAGICAL);
    if (target.isAlive()) {
        battle.applyGush(&target, 3);
    }
}

void Tidehunter::castSecond(Battle& battle, Hero&) {
    int center = getPosition();
    for (int i = 0; i < battle.totalHeroes; i++) {
        Hero* enemy = battle.heroes[i];
        if (enemy->isAlive() && getHeroTeam(enemy) != teamId &&
            Battle::dist(enemy->getPosition(), center) <= 3) {
            battle.dealDamage(this, enemy, 100, MAGICAL);
            battle.applyStun(enemy, 2);
        }
    }
}