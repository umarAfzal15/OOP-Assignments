#include <iostream>
#include <cstring>
#include <cstdint>

typedef uint32_t u32;
typedef uint64_t u64;

// Lock::crack() changes heat through Operation::addHeat, but Operation comes
// last: declare it here and define crack() after class Operation.
class Operation;

class Gadget {
public:
    Gadget(const char* name, char type, int bonus, int uses);
    Gadget(const Gadget& other);
    ~Gadget();
    const char* getName() const;
    char getType() const;
    int getBonus() const;
    int getUses() const;
    bool helps(char lockType) const;
    int effectiveBonus(char lockType) const;
    void consume(); // one use less, if any remain
    static int live();
private:
    Gadget& operator=(const Gadget&);
    char* name;
    char type;
    int bonus;
    int uses;
    static int liveCount;
};

int Gadget::liveCount = 0;

Gadget::Gadget(const char* name, char type, int bonus, int uses)
{
    this->name = new char[strlen(name) + 1];
    strcpy(this->name, name);
    this->type = type;
    this->bonus = bonus;
    this->uses = uses;
    liveCount++;
}

Gadget::Gadget(const Gadget& other)
{
    this->name = new char[strlen(other.name) + 1];
    strcpy(this->name, other.name);
    this->type = other.type;
    this->bonus = other.bonus;
    this->uses = other.uses;
    liveCount++;
}

Gadget::~Gadget()
{
    delete[] name;
    liveCount--;
}

const char* Gadget::getName() const
{
    return name;
}

char Gadget::getType() const
{
    return type;
}

int Gadget::getBonus() const
{
    return bonus;
}

int Gadget::getUses() const
{
    return uses;
}

bool Gadget::helps(char lockType) const
{
    if (uses > 0 && type == lockType) {
        return true;
    }
    else if (uses > 0 && type == '*') {
        return true;
    }
    else {
        return false;
    }
}

int Gadget::effectiveBonus(char lockType) const
{
    if (type == '*' && lockType == 'X') {
        return bonus / 2;
    }
    else {
        return bonus;
    }
}

void Gadget::consume()
{
    if (uses > 0) {
        uses--;
    }
}

int Gadget::live()
{
    return liveCount;
}

class Lock {
public:
    // "lock", type 'G', p1 = 0, p2 = 0, baseTime = 1
    Lock();
    Lock(const char* name, char type, u32 p1, u32 p2, int baseTime);
    ~Lock();
    const char* getName() const;
    char getType() const;
    int getBaseTime() const;
    // stays true after a lock with code 0 has been cracked
    bool isCracked() const;
    // the code if cracked, otherwise 0
    u32 getCode() const;
    // true if candidate is the code, computed forward from p1 and p2. Does
    // not use a stored code and does not crack the lock.
    bool verify(u32 candidate) const;
    u32 crack();
    int getRefCount() const; // starts at 0
    void addRef();
    // count - 1; true if the count is now 0 or below
    bool release();
    static int live();
private:
    Lock(const Lock&); // never defined: locks are shared
    Lock& operator=(const Lock&);
    char* name;
    char type;
    u32 p1;
    u32 p2;
    int baseTime;
    u32 code;
    bool cracked;
    int refCount;
    static int liveCount;
};

int Lock::liveCount = 0;

u32 scrambleOnce(u32 x)
{
    x = x ^ (x << 13);
    x = x ^ (x >> 17);
    x = x ^ (x << 5);
    return x;
}

u32 findCodeM(u32 a, u32 m)
{
    long long oldR = a;
    long long r = m;
    long long oldS = 1;
    long long s = 0;
    while (r != 0) {
        long long q = oldR / r;
        long long temp;
        temp = r;
        r = oldR - q * r;
        oldR = temp;
        temp = s;
        s = oldS - q * s;
        oldS = temp;
    }
    if (oldS < 0) {
        oldS = oldS + m;
    }
    return (u32)oldS;
}

u32 findCodeG(u32 g)
{
    u32 c = g;
    u32 shifted = g >> 1;
    while (shifted != 0) {
        c = c ^ shifted;
        shifted = shifted >> 1;
    }
    return c;
}

u32 undoLeftShift(u32 y, int s)
{
    u32 x = y;
    for (int i = 0; i < 32 / s + 1; i++) {
        x = y ^ (x << s);
    }
    return x;
}

u32 undoRightShift(u32 y, int s)
{
    u32 x = y;
    for (int i = 0; i < 32 / s + 1; i++) {
        x = y ^ (x >> s);
    }
    return x;
}

u32 findCodeX(u32 y, u32 k)
{
    u32 x = y;
    for (u32 round = 0; round < k; round++) {
        x = undoLeftShift(x, 5);
        x = undoRightShift(x, 17);
        x = undoLeftShift(x, 13);
    }
    return x;
}

Lock::Lock()
{
    this->name = new char[strlen("lock") + 1];
    strcpy(this->name, "lock");
    this->type = 'G';
    this->p1 = 0;
    this->p2 = 0;
    this->baseTime = 1;
    this->code = 0;
    this->cracked = false;
    this->refCount = 0;
    liveCount++;
}

Lock::Lock(const char* name, char type, u32 p1, u32 p2, int baseTime)
{
    this->name = new char[strlen(name) + 1];
    strcpy(this->name, name);
    this->type = type;
    this->p1 = p1;
    this->p2 = p2;
    this->baseTime = baseTime;
    this->code = 0;
    this->cracked = false;
    this->refCount = 0;
    liveCount++;
}

Lock::~Lock()
{
    delete[] name;
    liveCount--;
}

const char* Lock::getName() const
{
    return name;
}

char Lock::getType() const
{
    return type;
}

int Lock::getBaseTime() const
{
    return baseTime;
}

bool Lock::isCracked() const
{
    return cracked;
}

u32 Lock::getCode() const
{
    if (cracked == true) {
        return code;
    }
    else {
        return 0;
    }
}

bool Lock::verify(u32 candidate) const
{
    if (type == 'M') {
        if (candidate == 0 || candidate >= p2) {
            return false;
        }
        u64 product = (u64)p1 * candidate;
        if (product % p2 == 1) {
            return true;
        }
        else {
            return false;
        }
    }
    else if (type == 'G') {
        if ((candidate ^ (candidate >> 1)) == p1) {
            return true;
        }
        else {
            return false;
        }
    }
    else if (type == 'X') {
        u32 x = candidate;
        for (u32 i = 0; i < p2; i++) {
            x = scrambleOnce(x);
        }
        if (x == p1) {
            return true;
        }
        else {
            return false;
        }
    }
    else {
        return false;
    }
}

int Lock::getRefCount() const
{
    return refCount;
}

void Lock::addRef()
{
    refCount++;
}

bool Lock::release()
{
    refCount--;
    if (refCount <= 0) {
        return true;
    }
    else {
        return false;
    }
}

int Lock::live()
{
    return liveCount;
}

class Member {
public:
    Member(const char* name, int skill);
    Member(const Member& other);
    ~Member();
    const char* getName() const;
    int getSkill() const; // original skill
    int getJobs() const;
    int gadgetCount() const;
    const Gadget* getGadget(int index) const;
    int addGadget(const Gadget& gadget); // stores its own copy
    int addGadget(const char* name, char type, int bonus, int uses);
    int effectiveSkill() const;
    int bonusFor(char lockType) const;
    int timeFor(const Lock& lock) const; // changes nothing
    int work(const Lock& lock); // returns the time it took
    static int live();
private:
    Member& operator=(const Member&);
    char* name;
    int skill;
    int jobs;
    Gadget** gadgets;
    int numGadgets;
    int gadgetCap;
    static int liveCount;
};

int Member::liveCount = 0;

Member::Member(const char* name, int skill)
{
    this->name = new char[strlen(name) + 1];
    strcpy(this->name, name);
    this->skill = skill;
    this->jobs = 0;
    this->gadgetCap = 2;
    this->gadgets = new Gadget * [gadgetCap];
    this->numGadgets = 0;
    liveCount++;
}

Member::Member(const Member& other)
{
    this->name = new char[strlen(other.name) + 1];
    strcpy(this->name, other.name);
    this->skill = other.skill;
    this->jobs = other.jobs;
    this->gadgetCap = other.gadgetCap;
    this->gadgets = new Gadget * [gadgetCap];
    this->numGadgets = other.numGadgets;
    for (int i = 0; i < numGadgets; i++) {
        gadgets[i] = new Gadget(*other.gadgets[i]);
    }
    liveCount++;
}

Member::~Member()
{
    for (int i = 0; i < numGadgets; i++) {
        delete gadgets[i];
    }
    delete[] gadgets;
    delete[] name;
    liveCount--;
}

const char* Member::getName() const
{
    return name;
}

int Member::getSkill() const
{
    return skill;
}

int Member::getJobs() const
{
    return jobs;
}

int Member::gadgetCount() const
{
    return numGadgets;
}

const Gadget* Member::getGadget(int index) const
{
    if (index < 0 || index >= numGadgets) {
        return nullptr;
    }
    return gadgets[index];
}

int Member::addGadget(const Gadget& gadget)
{
    if (numGadgets >= 5) {
        return -1;
    }
    if (numGadgets == gadgetCap) {
        Gadget** bigger = new Gadget * [gadgetCap * 2];
        for (int i = 0; i < numGadgets; i++) {
            bigger[i] = gadgets[i];
        }
        delete[] gadgets;
        gadgets = bigger;
        gadgetCap = gadgetCap * 2;
    }
    gadgets[numGadgets] = new Gadget(gadget);
    numGadgets++;
    return numGadgets - 1;
}

int Member::addGadget(const char* name, char type, int bonus, int uses)
{
    if (numGadgets >= 5) {
        return -1;
    }
    Gadget temp(name, type, bonus, uses);
    return addGadget(temp);
}

int Member::effectiveSkill() const
{
    int s = skill - jobs / 3;
    if (s < 1) {
        s = 1;
    }
    return s;
}

int Member::bonusFor(char lockType) const
{
    int total = 0;
    for (int i = 0; i < numGadgets; i++) {
        if (gadgets[i]->helps(lockType) == true) {
            total = total + gadgets[i]->effectiveBonus(lockType);
        }
    }
    if (total > 100) {
        total = 100;
    }
    return total;
}

int Member::timeFor(const Lock& lock) const
{
    if (lock.isCracked() == true) {
        return 0;
    }
    int bonus = bonusFor(lock.getType());
    int top = lock.getBaseTime() * 100;
    int bottom = 100 + 10 * effectiveSkill() + bonus;
    return (top + bottom - 1) / bottom;
}

int Member::work(const Lock& lock)
{
    int time = timeFor(lock);
    for (int i = 0; i < numGadgets; i++) {
        if (gadgets[i]->helps(lock.getType()) == true) {
            gadgets[i]->consume();
        }
    }
    jobs++;
    return time;
}

int Member::live()
{
    return liveCount;
}

class Vault {
public:
    Vault(const char* name, u32 base, u64 exp, u32 m,
        int windowStart, int windowEnd);
    Vault(const Vault& other);
    ~Vault();
    const char* getName() const;
    int windowStart() const;
    int windowEnd() const;
    // Not taken (null, full, or this vault already holds this lock):
    // returns -1, no addRef, and the lock is NOT deleted (caller owns it).
    int addLock(Lock* lock);
    // Creates a new lock held only by this vault; -1 if full, nothing
    // created.
    int addLock(const char* name, char type, u32 p1, u32 p2, int baseTime);
    // Later locks move one place up. false for a bad index.
    bool removeLock(int index);
    int findLock(const char* name) const;
    int lockCount() const;
    int capacity() const; // never shrinks
    int crackedCount() const;
    const Lock* getLock(int index) const;
    Lock* getLock(int index);
    bool isOpen() const;
    u32 key() const;
    int noise() const;
    u32 loot() const;
    static int live();
private:
    Vault& operator=(const Vault&);
    char* name;
    u32 base;
    u64 exp;
    u32 m;
    int startTime;
    int endTime;
    Lock** locks;
    int numLocks;
    int lockCap;
    static int liveCount;
};

int Vault::liveCount = 0;

Vault::Vault(const char* name, u32 base, u64 exp, u32 m,
    int windowStart, int windowEnd)
{
    this->name = new char[strlen(name) + 1];
    strcpy(this->name, name);
    this->base = base;
    this->exp = exp;
    this->m = m;
    this->startTime = windowStart;
    this->endTime = windowEnd;
    this->lockCap = 2;
    this->locks = new Lock * [lockCap];
    this->numLocks = 0;
    liveCount++;
}

Vault::Vault(const Vault& other)
{
    this->name = new char[strlen(other.name) + 1];
    strcpy(this->name, other.name);
    this->base = other.base;
    this->exp = other.exp;
    this->m = other.m;
    this->startTime = other.startTime;
    this->endTime = other.endTime;
    this->lockCap = other.lockCap;
    this->locks = new Lock * [lockCap];
    this->numLocks = other.numLocks;
    for (int i = 0; i < numLocks; i++) {
        locks[i] = other.locks[i];
        locks[i]->addRef();
    }
    liveCount++;
}

Vault::~Vault()
{
    for (int i = 0; i < numLocks; i++) {
        if (locks[i]->release() == true) {
            delete locks[i];
        }
    }
    delete[] locks;
    delete[] name;
    liveCount--;
}

const char* Vault::getName() const
{
    return name;
}

int Vault::windowStart() const
{
    return startTime;
}

int Vault::windowEnd() const
{
    return endTime;
}

int Vault::addLock(Lock* lock)
{
    if (lock == nullptr) {
        return -1;
    }
    if (numLocks >= 20) {
        return -1;
    }
    for (int i = 0; i < numLocks; i++) {
        if (locks[i] == lock) {
            return -1;
        }
    }
    if (numLocks == lockCap) {
        Lock** bigger = new Lock * [lockCap * 2];
        for (int i = 0; i < numLocks; i++) {
            bigger[i] = locks[i];
        }
        delete[] locks;
        locks = bigger;
        lockCap = lockCap * 2;
    }
    locks[numLocks] = lock;
    lock->addRef();
    numLocks++;
    return numLocks - 1;
}

int Vault::addLock(const char* name, char type, u32 p1, u32 p2, int baseTime)
{
    if (numLocks >= 20) {
        return -1;
    }
    Lock* newLock = new Lock(name, type, p1, p2, baseTime);
    return addLock(newLock);
}

bool Vault::removeLock(int index)
{
    if (index < 0 || index >= numLocks) {
        return false;
    }
    Lock* removed = locks[index];
    for (int i = index; i < numLocks - 1; i++) {
        locks[i] = locks[i + 1];
    }
    numLocks--;
    if (removed->release() == true) {
        delete removed;
    }
    return true;
}

int Vault::findLock(const char* name) const
{
    for (int i = 0; i < numLocks; i++) {
        if (strcmp(locks[i]->getName(), name) == 0) {
            return i;
        }
    }
    return -1;
}

int Vault::lockCount() const
{
    return numLocks;
}

int Vault::capacity() const
{
    return lockCap;
}

int Vault::crackedCount() const
{
    int total = 0;
    for (int i = 0; i < numLocks; i++) {
        if (locks[i]->isCracked() == true) {
            total++;
        }
    }
    return total;
}

const Lock* Vault::getLock(int index) const
{
    if (index < 0 || index >= numLocks) {
        return nullptr;
    }
    return locks[index];
}

Lock* Vault::getLock(int index)
{
    if (index < 0 || index >= numLocks) {
        return nullptr;
    }
    return locks[index];
}

bool Vault::isOpen() const
{
    return crackedCount() == numLocks;
}

u32 Vault::key() const
{
    if (isOpen() == false) {
        return 0;
    }
    u32 k = 0;
    for (int i = 0; i < numLocks; i++) {
        k = ((k << 5) | (k >> 27)) ^ locks[i]->getCode();
    }
    return k;
}

int Vault::noise() const
{
    u32 k = key();
    int ones = 0;
    while (k > 0) {
        if (k % 2 == 1) {
            ones++;
        }
        k = k / 2;
    }
    return ones;
}

u32 Vault::loot() const
{
    u64 result = 1 % (u64)m;
    u64 b = base % (u64)m;
    u64 e = exp;
    while (e > 0) {
        if (e % 2 == 1) {
            result = (result * b) % m;
        }
        b = (b * b) % m;
        e = e / 2;
    }
    return (u32)result;
}

int Vault::live()
{
    return liveCount;
}

class Crew {
public:
    Crew(const char* name);
    Crew(const Crew& other);
    ~Crew();
    const char* getName() const;
    int memberCount() const;
    int addMember(const Member& member); // stores its own copy
    int addMember(const char* name, int skill);
    const Member* getMember(int index) const;
    Member* getMember(int index);
    int findMember(const char* name) const;
    // const; may use temporary objects, but live() counters must be back to
    // their old values on return. -1 if the crew has no members.
    int estimate(const Vault& vault) const;
    // Only called on a crew with at least one member.
    int execute(Vault& vault);
    static int live();
private:
    Crew& operator=(const Crew&);
    int schedule(const Vault& vault, Member** team, int*& order, int& n) const;
    char* name;
    Member** members;
    int numMembers;
    int memberCap;
    static int liveCount;
};

int Crew::liveCount = 0;

Crew::Crew(const char* name)
{
    this->name = new char[strlen(name) + 1];
    strcpy(this->name, name);
    this->memberCap = 2;
    this->members = new Member * [memberCap];
    this->numMembers = 0;
    liveCount++;
}

Crew::Crew(const Crew& other)
{
    this->name = new char[strlen(other.name) + 1];
    strcpy(this->name, other.name);
    this->memberCap = other.memberCap;
    this->members = new Member * [memberCap];
    this->numMembers = other.numMembers;
    for (int i = 0; i < numMembers; i++) {
        members[i] = new Member(*other.members[i]);
    }
    liveCount++;
}

Crew::~Crew()
{
    for (int i = 0; i < numMembers; i++) {
        delete members[i];
    }
    delete[] members;
    delete[] name;
    liveCount--;
}

const char* Crew::getName() const
{
    return name;
}

int Crew::memberCount() const
{
    return numMembers;
}

int Crew::addMember(const Member& member)
{
    if (numMembers >= 20) {
        return -1;
    }
    if (numMembers == memberCap) {
        Member** bigger = new Member * [memberCap * 2];
        for (int i = 0; i < numMembers; i++) {
            bigger[i] = members[i];
        }
        delete[] members;
        members = bigger;
        memberCap = memberCap * 2;
    }
    members[numMembers] = new Member(member);
    numMembers++;
    return numMembers - 1;
}

int Crew::addMember(const char* name, int skill)
{
    if (numMembers >= 20) {
        return -1;
    }
    Member temp(name, skill);
    return addMember(temp);
}

const Member* Crew::getMember(int index) const
{
    if (index < 0 || index >= numMembers) {
        return nullptr;
    }
    return members[index];
}

Member* Crew::getMember(int index)
{
    if (index < 0 || index >= numMembers) {
        return nullptr;
    }
    return members[index];
}

int Crew::findMember(const char* name) const
{
    for (int i = 0; i < numMembers; i++) {
        if (strcmp(members[i]->getName(), name) == 0) {
            return i;
        }
    }
    return -1;
}

int Crew::schedule(const Vault& vault, Member** team, int*& order, int& n) const
{
    n = 0;
    for (int i = 0; i < vault.lockCount(); i++) {
        if (vault.getLock(i)->isCracked() == false) {
            n++;
        }
    }
    order = new int[n];
    int pos = 0;
    for (int i = 0; i < vault.lockCount(); i++) {
        if (vault.getLock(i)->isCracked() == false) {
            order[pos] = i;
            pos++;
        }
    }
    for (int i = 1; i < n; i++) {
        int key = order[i];
        int j = i - 1;
        while (j >= 0 && vault.getLock(order[j])->getBaseTime() < vault.getLock(key)->getBaseTime()) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
    int penalty = 0;
    if (numMembers > 3) {
        penalty = 1;
    }
    int* finish = new int[numMembers];
    for (int i = 0; i < numMembers; i++) {
        finish[i] = 0;
    }
    for (int k = 0; k < n; k++) {
        const Lock* lock = vault.getLock(order[k]);
        int best = 0;
        int bestValue = finish[0] + team[0]->timeFor(*lock) + penalty;
        for (int i = 1; i < numMembers; i++) {
            int candidate = finish[i] + team[i]->timeFor(*lock) + penalty;
            if (candidate < bestValue) {
                bestValue = candidate;
                best = i;
            }
        }
        finish[best] = bestValue;
        team[best]->work(*lock);
    }
    int duration = 1;
    for (int i = 0; i < numMembers; i++) {
        if (finish[i] > duration) {
            duration = finish[i];
        }
    }
    delete[] finish;
    return duration;
}

int Crew::estimate(const Vault& vault) const
{
    if (numMembers == 0) {
        return -1;
    }
    Member** temp = new Member * [numMembers];
    for (int i = 0; i < numMembers; i++) {
        temp[i] = new Member(*members[i]);
    }
    int* order = nullptr;
    int n = 0;
    int duration = schedule(vault, temp, order, n);
    delete[] order;
    for (int i = 0; i < numMembers; i++) {
        delete temp[i];
    }
    delete[] temp;
    return duration;
}

int Crew::execute(Vault& vault)
{
    int* order = nullptr;
    int n = 0;
    int duration = schedule(vault, members, order, n);
    for (int k = 0; k < n; k++) {
        vault.getLock(order[k])->crack();
    }
    delete[] order;
    return duration;
}

int Crew::live()
{
    return liveCount;
}

class Operation {
public:
    Operation(const char* codename);
    Operation(const Operation& other); // the backup plan
    ~Operation();
    const char* getName() const;
    void setName(const char* name);
    int addCrew(const Crew& crew); // stores its own copy
    int addCrew(const char* name);
    int addVault(const Vault& vault); // own copy, locks stay shared
    int addVault(const char* name, u32 base, u64 exp, u32 m,
        int windowStart, int windowEnd);
    int crewCount() const;
    int vaultCount() const;
    const Crew* getCrew(int index) const;
    Crew* getCrew(int index);
    const Vault* getVault(int index) const;
    Vault* getVault(int index);
    int findCrew(const char* name) const;
    int findVault(const char* name) const;
    void printPlan() const;
    // Prints, marks the operation done and returns the total loot. If it is
    // already done: prints nothing, returns the loot of the first run.
    u64 execute();
    bool isDone() const;
    u64 totalLoot() const; // 0 before the first execute
    static int getHeat();
    // delta may be negative; clamp to 0..100
    static void addHeat(int delta);
    static void resetHeat(); // heat = 0
    static int live();
private:
    Operation& operator=(const Operation&);
    void makePlan(int* crewOf, int* startOf, int* endOf) const;
    int vaultsOfCrew(int c, const int* crewOf, const int* startOf, int* order) const;
    char* name;
    Crew** crews;
    int numCrews;
    int crewCap;
    Vault** vaults;
    int numVaults;
    int vaultCap;
    bool done;
    u64 lootTotal;
    static int heat;
    static int liveCount;
};

int Operation::heat = 0;
int Operation::liveCount = 0;

Operation::Operation(const char* codename)
{
    this->name = new char[strlen(codename) + 1];
    strcpy(this->name, codename);
    this->crewCap = 2;
    this->crews = new Crew * [crewCap];
    this->numCrews = 0;
    this->vaultCap = 2;
    this->vaults = new Vault * [vaultCap];
    this->numVaults = 0;
    this->done = false;
    this->lootTotal = 0;
    liveCount++;
}

Operation::Operation(const Operation& other)
{
    this->name = new char[strlen(other.name) + 1];
    strcpy(this->name, other.name);
    this->crewCap = other.crewCap;
    this->crews = new Crew * [crewCap];
    this->numCrews = other.numCrews;
    for (int i = 0; i < numCrews; i++) {
        crews[i] = new Crew(*other.crews[i]);
    }
    this->vaultCap = other.vaultCap;
    this->vaults = new Vault * [vaultCap];
    this->numVaults = other.numVaults;
    for (int i = 0; i < numVaults; i++) {
        vaults[i] = new Vault(*other.vaults[i]);
    }
    this->done = false;
    this->lootTotal = 0;
    liveCount++;
    addHeat(3);
}

Operation::~Operation()
{
    for (int i = 0; i < numCrews; i++) {
        delete crews[i];
    }
    delete[] crews;
    for (int i = 0; i < numVaults; i++) {
        delete vaults[i];
    }
    delete[] vaults;
    delete[] name;
    liveCount--;
    addHeat(-2);
}

const char* Operation::getName() const
{
    return name;
}

void Operation::setName(const char* name)
{
    char* newName = new char[strlen(name) + 1];
    strcpy(newName, name);
    delete[] this->name;
    this->name = newName;
}

int Operation::addCrew(const Crew& crew)
{
    if (numCrews >= 20) {
        return -1;
    }
    if (numCrews == crewCap) {
        Crew** bigger = new Crew * [crewCap * 2];
        for (int i = 0; i < numCrews; i++) {
            bigger[i] = crews[i];
        }
        delete[] crews;
        crews = bigger;
        crewCap = crewCap * 2;
    }
    crews[numCrews] = new Crew(crew);
    numCrews++;
    return numCrews - 1;
}

int Operation::addCrew(const char* name)
{
    if (numCrews >= 20) {
        return -1;
    }
    Crew temp(name);
    return addCrew(temp);
}

int Operation::addVault(const Vault& vault)
{
    if (numVaults >= 50) {
        return -1;
    }
    if (numVaults == vaultCap) {
        Vault** bigger = new Vault * [vaultCap * 2];
        for (int i = 0; i < numVaults; i++) {
            bigger[i] = vaults[i];
        }
        delete[] vaults;
        vaults = bigger;
        vaultCap = vaultCap * 2;
    }
    vaults[numVaults] = new Vault(vault);
    numVaults++;
    return numVaults - 1;
}

int Operation::addVault(const char* name, u32 base, u64 exp, u32 m,
    int windowStart, int windowEnd)
{
    if (numVaults >= 50) {
        return -1;
    }
    Vault temp(name, base, exp, m, windowStart, windowEnd);
    return addVault(temp);
}

int Operation::crewCount() const
{
    return numCrews;
}

int Operation::vaultCount() const
{
    return numVaults;
}

const Crew* Operation::getCrew(int index) const
{
    if (index < 0 || index >= numCrews) {
        return nullptr;
    }
    return crews[index];
}

Crew* Operation::getCrew(int index)
{
    if (index < 0 || index >= numCrews) {
        return nullptr;
    }
    return crews[index];
}

const Vault* Operation::getVault(int index) const
{
    if (index < 0 || index >= numVaults) {
        return nullptr;
    }
    return vaults[index];
}

Vault* Operation::getVault(int index)
{
    if (index < 0 || index >= numVaults) {
        return nullptr;
    }
    return vaults[index];
}

int Operation::findCrew(const char* name) const
{
    for (int i = 0; i < numCrews; i++) {
        if (strcmp(crews[i]->getName(), name) == 0) {
            return i;
        }
    }
    return -1;
}

int Operation::findVault(const char* name) const
{
    for (int i = 0; i < numVaults; i++) {
        if (strcmp(vaults[i]->getName(), name) == 0) {
            return i;
        }
    }
    return -1;
}

void Operation::makePlan(int* crewOf, int* startOf, int* endOf) const
{
    for (int v = 0; v < numVaults; v++) {
        crewOf[v] = -1;
        startOf[v] = 0;
        endOf[v] = 0;
    }
    for (int c = 0; c < numCrews; c++) {
        if (crews[c]->memberCount() > 0) {
            int* feasible = new int[numVaults];
            int n = 0;
            for (int v = 0; v < numVaults; v++) {
                if (crewOf[v] == -1) {
                    int T = crews[c]->estimate(*vaults[v]);
                    int start = vaults[v]->windowStart();
                    int end = start + T;
                    if (end <= vaults[v]->windowEnd()) {
                        startOf[v] = start;
                        endOf[v] = end;
                        feasible[n] = v;
                        n++;
                    }
                }
            }
            for (int i = 1; i < n; i++) {
                int key = feasible[i];
                int j = i - 1;
                while (j >= 0 && endOf[feasible[j]] > endOf[key]) {
                    feasible[j + 1] = feasible[j];
                    j--;
                }
                feasible[j + 1] = key;
            }
            int* p = new int[n + 1];
            u64* best = new u64[n + 1];
            p[0] = 0;
            best[0] = 0;
            for (int i = 1; i <= n; i++) {
                int me = feasible[i - 1];
                p[i] = 0;
                for (int j = i - 1; j >= 1; j--) {
                    if (endOf[feasible[j - 1]] <= startOf[me]) {
                        p[i] = j;
                        break;
                    }
                }
                u64 take = vaults[me]->loot() + best[p[i]];
                if (take > best[i - 1]) {
                    best[i] = take;
                }
                else {
                    best[i] = best[i - 1];
                }
            }
            int i = n;
            while (i > 0) {
                if (best[i] == best[i - 1]) {
                    i = i - 1;
                }
                else {
                    crewOf[feasible[i - 1]] = c;
                    i = p[i];
                }
            }
            delete[] feasible;
            delete[] p;
            delete[] best;
        }
    }
}

int Operation::vaultsOfCrew(int c, const int* crewOf, const int* startOf, int* order) const
{
    int n = 0;
    for (int v = 0; v < numVaults; v++) {
        if (crewOf[v] == c) {
            order[n] = v;
            n++;
        }
    }
    for (int i = 1; i < n; i++) {
        int key = order[i];
        int j = i - 1;
        while (j >= 0 && startOf[order[j]] > startOf[key]) {
            order[j + 1] = order[j];
            j--;
        }
        order[j + 1] = key;
    }
    return n;
}

void Operation::printPlan() const
{
    int* crewOf = new int[numVaults];
    int* startOf = new int[numVaults];
    int* endOf = new int[numVaults];
    int* order = new int[numVaults];
    makePlan(crewOf, startOf, endOf);
    std::cout << "PLAN " << name << "\n";
    for (int c = 0; c < numCrews; c++) {
        int n = vaultsOfCrew(c, crewOf, startOf, order);
        if (n == 0) {
            std::cout << "Crew " << crews[c]->getName() << " -> (idle) loot=0\n";
        }
        else {
            u64 total = 0;
            std::cout << "Crew " << crews[c]->getName() << " ->";
            for (int k = 0; k < n; k++) {
                int v = order[k];
                std::cout << " " << vaults[v]->getName() << "[" << startOf[v] << "," << endOf[v] << ")";
                total = total + vaults[v]->loot();
            }
            std::cout << " loot=" << total << "\n";
        }
    }
    std::cout << "Unassigned:";
    int unassigned = 0;
    for (int v = 0; v < numVaults; v++) {
        if (crewOf[v] == -1) {
            std::cout << " " << vaults[v]->getName();
            unassigned++;
        }
    }
    if (unassigned == 0) {
        std::cout << " none";
    }
    std::cout << "\n";
    delete[] crewOf;
    delete[] startOf;
    delete[] endOf;
    delete[] order;
}

u64 Operation::execute()
{
    if (done == true) {
        return lootTotal;
    }
    int* crewOf = new int[numVaults];
    int* startOf = new int[numVaults];
    int* endOf = new int[numVaults];
    int* order = new int[numVaults];
    makePlan(crewOf, startOf, endOf);
    u64 total = 0;
    for (int c = 0; c < numCrews; c++) {
        int n = vaultsOfCrew(c, crewOf, startOf, order);
        int busyUntil = 0;
        for (int k = 0; k < n; k++) {
            Vault* vault = vaults[order[k]];
            if (getHeat() == 100) {
                std::cout << "[" << crews[c]->getName() << "] " << vault->getName() << " ABORT heat=" << getHeat() << "\n";
            }
            else {
                int start = vault->windowStart();
                if (busyUntil > start) {
                    start = busyUntil;
                }
                bool alert = false;
                if (getHeat() >= 60) {
                    alert = true;
                }
                int T = crews[c]->execute(*vault);
                if (alert == true) {
                    T = (3 * T + 1) / 2;
                }
                int finish = start + T;
                busyUntil = finish;
                if (finish <= vault->windowEnd()) {
                    total = total + vault->loot();
                    addHeat(vault->noise() / 8);
                    std::cout << "[" << crews[c]->getName() << "] " << vault->getName() << " start=" << start << " finish=" << finish << " OK heat=" << getHeat() << "\n";
                }
                else {
                    addHeat(10);
                    std::cout << "[" << crews[c]->getName() << "] " << vault->getName() << " start=" << start << " finish=" << finish << " BLOWN heat=" << getHeat() << "\n";
                }
            }
        }
    }
    std::cout << "TOTAL LOOT " << total << "\n";
    std::cout << "HEAT " << getHeat() << "\n";
    delete[] crewOf;
    delete[] startOf;
    delete[] endOf;
    delete[] order;
    done = true;
    lootTotal = total;
    return lootTotal;
}

bool Operation::isDone() const
{
    return done;
}

u64 Operation::totalLoot() const
{
    return lootTotal;
}

int Operation::getHeat()
{
    return heat;
}

void Operation::addHeat(int delta)
{
    heat = heat + delta;
    if (heat < 0) {
        heat = 0;
    }
    else if (heat > 100) {
        heat = 100;
    }
}

void Operation::resetHeat()
{
    heat = 0;
}

int Operation::live()
{
    return liveCount;
}

u32 Lock::crack()
{
    if (cracked == true) {
        return code;
    }
    if (type == 'M') {
        code = findCodeM(p1, p2);
    }
    else if (type == 'G') {
        code = findCodeG(p1);
    }
    else {
        code = findCodeX(p1, p2);
    }
    cracked = true;
    if (type == 'X' && p2 >= 50000) {
        Operation::addHeat(3);
    }
    else {
        Operation::addHeat(1);
    }
    return code;
}