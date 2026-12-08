#include <iostream>
#include <string>
using namespace std;

enum ResourceKind { MEDIC, ENGINEER, AMBULANCE, TRUCK };

struct Phase {
    int duration;
    int medical;
    int engineering;
    int patients;
    int cargo;
    int minQualification;
};

struct PhaseRequest {
    int taskForceId;
    int start;
};

enum PlanCode {
    PLAN_OK,
    BAD_INPUT,
    BAD_COVERAGE,
    BAD_WINDOW,
    BAD_RESOURCE,
    CONFLICT,
    OVER_BUDGET
};

struct PlanResult {
    PlanCode code;
    long long cost;
    int resourceId;
    int phaseIndex;
};

enum DeploymentState { COMMITTED, EXECUTED, CANCELLED };

// 1. RESOURCE HIERARCHY (Resource -> Responder / Vehicle -> Concrete Classes)

class Resource {
private:
    int id;
    string name;
    ResourceKind kind;
    int hourlyRate;
    bool serviceable;
    int wear;
    bool valid;

    friend class Centre;
    Resource(const Resource&);
    Resource& operator=(const Resource&);

protected:
    void invalidate() { valid = false; }

    Resource(int resId, const string& resName, ResourceKind resKind, int rate) {
        id = resId;
        name = resName;
        kind = resKind;
        hourlyRate = rate;
        serviceable = true;
        wear = 0;

        if (resId < 1 || resId > 1000000 || resName.empty() || rate < 0 || rate > 10000) {
            valid = false;
        }
        else {
            valid = true;
        }
    }

    ~Resource() {}

public:
    int getId() const { return id; }
    const string& getName() const { return name; }
    ResourceKind getKind() const { return kind; }
    bool isValid() const { return valid; }
    bool isServiceable() const { return valid && serviceable && wear < 80; }
    int getWear() const { return wear; }
    int getRate() const { return hourlyRate; }

    void setServiceable(bool value) {
        if (!valid) return;
        serviceable = value;
    }
};

class Responder : public Resource {
private:
    int qualification;
    int maxWork;

    Responder(const Responder&);
    Responder& operator=(const Responder&);

protected:
    Responder(int id, const string& name, ResourceKind kind, int rate,
        int qual, int maxWorkMins)
        : Resource(id, name, kind, rate) {
        qualification = qual;
        maxWork = maxWorkMins;
        if (qual < 1 || qual > 5 || maxWorkMins < 1 || maxWorkMins > 480) {
            invalidate();
        }
    }

    ~Responder() {}

public:
    int getQualification() const { return qualification; }
    int getMaxWork() const { return maxWork; }
};

class Vehicle : public Resource {
private:
    int seats;
    int preparation;

    Vehicle(const Vehicle&);
    Vehicle& operator=(const Vehicle&);

protected:
    Vehicle(int id, const string& name, ResourceKind kind, int rate,
        int seatCount, int prepMins)
        : Resource(id, name, kind, rate) {
        seats = seatCount;
        preparation = prepMins;
        if (seatCount < 1 || seatCount > 50 || prepMins < 0 || prepMins > 120) {
            invalidate();
        }
    }

    ~Vehicle() {}

public:
    int getSeats() const { return seats; }
    int getPreparation() const { return preparation; }
};

class Medic : public Responder {
private:
    int treatment;
    Medic(const Medic&);
    Medic& operator=(const Medic&);

public:
    Medic(int id, const string& name, int rate, int qualification, int maxWork, int treatmentCap)
        : Responder(id, name, MEDIC, rate, qualification, maxWork) {
        treatment = treatmentCap;
        if (treatmentCap < 1 || treatmentCap > 100) {
            invalidate();
        }
    }
    ~Medic() = default;

    int getTreatment() const { return treatment; }
};

class Engineer : public Responder {
private:
    int engineering;
    Engineer(const Engineer&);
    Engineer& operator=(const Engineer&);

public:
    Engineer(int id, const string& name, int rate, int qualification, int maxWork, int engineeringCap)
        : Responder(id, name, ENGINEER, rate, qualification, maxWork) {
        engineering = engineeringCap;
        if (engineeringCap < 1 || engineeringCap > 100) {
            invalidate();
        }
    }
    ~Engineer() = default;

    int getEngineering() const { return engineering; }
};

class Ambulance : public Vehicle {
private:
    int patients;
    Ambulance(const Ambulance&);
    Ambulance& operator=(const Ambulance&);

public:
    Ambulance(int id, const string& name, int rate, int seats, int prep, int patientCap)
        : Vehicle(id, name, AMBULANCE, rate, seats, prep) {
        patients = patientCap;
        if (patientCap < 1 || patientCap > 20) {
            invalidate();
        }
    }
    ~Ambulance() = default;

    int getPatients() const { return patients; }
};

class TransportTruck : public Vehicle {
private:
    int cargo;
    TransportTruck(const TransportTruck&);
    TransportTruck& operator=(const TransportTruck&);

public:
    TransportTruck(int id, const string& name, int rate, int seats, int prep, int cargoCap)
        : Vehicle(id, name, TRUCK, rate, seats, prep) {
        cargo = cargoCap;
        if (cargoCap < 1 || cargoCap > 1000) {
            invalidate();
        }
    }
    ~TransportTruck() = default;

    int getCargo() const { return cargo; }
};

// 2. TASKFORCE (Aggregation: borrows Resource*)

class TaskForce {
private:
    int id;
    string name;
    Resource** members;
    int memberCount;
    int memberCapacity;

    friend class Centre;
    TaskForce& operator=(const TaskForce&);

    bool addResourcePointer(Resource* r) {
        if (r == nullptr) return false;
        for (int i = 0; i < memberCount; i++) {
            if (members[i]->getId() == r->getId()) return false;
        }
        if (memberCount == memberCapacity) {
            int newCap = (memberCapacity == 0) ? 2 : memberCapacity * 2;
            Resource** newArr = new Resource * [newCap];
            for (int i = 0; i < memberCount; i++) {
                newArr[i] = members[i];
            }
            delete[] members;
            members = newArr;
            memberCapacity = newCap;
        }
        members[memberCount++] = r;
        return true;
    }

    bool removeResourceById(int resourceId) {
        int found = -1;
        for (int i = 0; i < memberCount; i++) {
            if (members[i]->getId() == resourceId) {
                found = i;
                break;
            }
        }
        if (found == -1) return false;
        for (int i = found; i < memberCount - 1; i++) {
            members[i] = members[i + 1];
        }
        memberCount--;
        return true;
    }

public:
    TaskForce(int forceId, const string& forceName) {
        id = forceId;
        name = forceName;
        members = nullptr;
        memberCount = 0;
        memberCapacity = 0;
    }

    TaskForce(const TaskForce& other) {
        id = other.id;
        name = other.name;
        memberCount = other.memberCount;
        memberCapacity = other.memberCapacity;
        if (memberCapacity == 0) {
            members = nullptr;
        }
        else {
            members = new Resource * [memberCapacity];
            for (int i = 0; i < memberCount; i++) {
                members[i] = other.members[i];
            }
        }
    }

    ~TaskForce() {
        delete[] members; // Never delete borrowed Resource*
    }

    int getId() const { return id; }
    const string& getName() const { return name; }
    int count() const { return memberCount; }

    const Resource* member(int index) const {
        if (index < 0 || index >= memberCount) return nullptr;
        return members[index];
    }
};


// 3. INCIDENT (Composition: owns Phase array)

class Incident {
private:
    int id;
    string name;
    int openTime;
    int closeTime;
    long long budget;
    bool valid;

    Phase* phases;
    int numPhases;
    int phaseCapacity;

    friend class Centre;
    Incident& operator=(const Incident&);

public:
    Incident(int incId, const string& incName, int open, int close, long long maxBudget) {
        id = incId;
        name = incName;
        openTime = open;
        closeTime = close;
        budget = maxBudget;
        phases = nullptr;
        numPhases = 0;
        phaseCapacity = 0;

        if (incId < 1 || incId > 1000000 || incName.empty() ||
            open < 0 || close <= open || close > 1000000 || maxBudget < 0) {
            valid = false;
        }
        else {
            valid = true;
        }
    }

    Incident(const Incident& other) {
        id = other.id;
        name = other.name;
        openTime = other.openTime;
        closeTime = other.closeTime;
        budget = other.budget;
        valid = other.valid;
        numPhases = other.numPhases;
        phaseCapacity = other.phaseCapacity;

        if (phaseCapacity == 0) {
            phases = nullptr;
        }
        else {
            phases = new Phase[phaseCapacity];
            for (int i = 0; i < numPhases; i++) {
                phases[i] = other.phases[i];
            }
        }
    }

    ~Incident() {
        delete[] phases;
    }

    int getId() const { return id; }
    const string& getName() const { return name; }
    int phaseCount() const { return numPhases; }

    bool addPhase(const Phase phase) {
        if (!valid) return false;
        if (phase.duration < 1 || phase.duration > 480) return false;
        if (phase.medical < 0 || phase.medical > 200) return false;
        if (phase.engineering < 0 || phase.engineering > 200) return false;
        if (phase.patients < 0 || phase.patients > 100) return false;
        if (phase.cargo < 0 || phase.cargo > 2000) return false;
        if (phase.minQualification < 1 || phase.minQualification > 5) return false;
        if (phase.medical == 0 && phase.engineering == 0 &&
            phase.patients == 0 && phase.cargo == 0) {
            return false; // At least one capacity requirement must be positive
        }

        if (numPhases == phaseCapacity) {
            int newCap = (phaseCapacity == 0) ? 2 : phaseCapacity * 2;
            Phase* newArr = new Phase[newCap];
            for (int i = 0; i < numPhases; i++) {
                newArr[i] = phases[i];
            }
            delete[] phases;
            phases = newArr;
            phaseCapacity = newCap;
        }
        phases[numPhases++] = phase;
        return true;
    }

    const Phase* phase(int index) const {
        if (index < 0 || index >= numPhases) return nullptr;
        return &phases[index];
    }

    int getOpen() const { return openTime; }
    int getClose() const { return closeTime; }
    long long getBudget() const { return budget; }
};

// 4. DEPLOYMENT (Saved snapshot of a committed plan)

class Deployment {
private:
    struct ReservationRecord {
        Resource* ptr; // Borrowed pointer (cleared on cancel)
        int resourceId;
        string resourceName;
        int startMinute;
        int endMinute;
    };

    struct PhaseSnapshot {
        int taskForceId;
        int start;
        int end;
        Resource** members;
        int memberCount;
    };

    int id;
    int incidentId;
    string incidentName;
    DeploymentState state;
    long long cost;

    PhaseSnapshot* savedPhases;
    int numPhases;

    ReservationRecord* reservations;
    int numResources;

    friend class Centre;
    Deployment& operator=(const Deployment&);

    Deployment(int depId, int incId, const string& incName, long long totalCost,
        int phaseCnt, int resCnt) {
        id = depId;
        incidentId = incId;
        incidentName = incName;
        state = COMMITTED;
        cost = totalCost;
        numPhases = phaseCnt;
        numResources = resCnt;

        savedPhases = (numPhases > 0) ? new PhaseSnapshot[numPhases] : nullptr;
        for (int i = 0; i < numPhases; i++) {
            savedPhases[i].taskForceId = -1;
            savedPhases[i].start = 0;
            savedPhases[i].end = 0;
            savedPhases[i].members = nullptr;
            savedPhases[i].memberCount = 0;
        }

        reservations = (numResources > 0) ? new ReservationRecord[numResources] : nullptr;
    }

public:
    Deployment(const Deployment& other) {
        id = other.id;
        incidentId = other.incidentId;
        incidentName = other.incidentName;
        state = other.state;
        cost = other.cost;
        numPhases = other.numPhases;
        numResources = other.numResources;

        if (numPhases == 0) {
            savedPhases = nullptr;
        }
        else {
            savedPhases = new PhaseSnapshot[numPhases];
            for (int i = 0; i < numPhases; i++) {
                savedPhases[i].taskForceId = other.savedPhases[i].taskForceId;
                savedPhases[i].start = other.savedPhases[i].start;
                savedPhases[i].end = other.savedPhases[i].end;
                savedPhases[i].memberCount = other.savedPhases[i].memberCount;
                int mCnt = savedPhases[i].memberCount;
                if (mCnt == 0) {
                    savedPhases[i].members = nullptr;
                }
                else {
                    savedPhases[i].members = new Resource * [mCnt];
                    for (int j = 0; j < mCnt; j++) {
                        savedPhases[i].members[j] = other.savedPhases[i].members[j];
                    }
                }
            }
        }

        if (numResources == 0) {
            reservations = nullptr;
        }
        else {
            reservations = new ReservationRecord[numResources];
            for (int i = 0; i < numResources; i++) {
                reservations[i] = other.reservations[i];
            }
        }
    }

    ~Deployment() {
        for (int i = 0; i < numPhases; i++) {
            delete[] savedPhases[i].members;
        }
        delete[] savedPhases;
        delete[] reservations;
    }

    int getId() const { return id; }
    int getIncidentId() const { return incidentId; }
    DeploymentState getState() const { return state; }
    long long getCost() const { return cost; }
    int phaseCount() const { return numPhases; }
    int resourceCount() const { return numResources; }
};

// 5. CENTRE (Coordinator & Owner of TaskForces, Incident copies, Deployments)

class Centre {
private:
    Resource** resources;
    int resCount;
    int resCapacity;

    TaskForce** taskForces;
    int tfCount;
    int tfCapacity;

    Incident** incidents;
    int incCount;
    int incCapacity;

    Deployment** deployments;
    int depCount;
    int depCapacity;

    Centre(const Centre&);
    Centre& operator=(const Centre&);

    // Helper structure to aggregate distinct resource usage during evaluation
    struct CandidateUsage {
        Resource* res;
        int firstStart;
        int lastEnd;
        int reservedStart;
        int reservedEnd;
        long long cost;
    };

    bool addResourceCommon(Resource* r) {
        if (r == nullptr || !r->isValid()) return false;
        for (int i = 0; i < resCount; i++) {
            if (resources[i] == r || resources[i]->getId() == r->getId()) {
                return false;
            }
        }
        if (resCount == resCapacity) {
            int newCap = (resCapacity == 0) ? 2 : resCapacity * 2;
            Resource** newArr = new Resource * [newCap];
            for (int i = 0; i < resCount; i++) newArr[i] = resources[i];
            delete[] resources;
            resources = newArr;
            resCapacity = newCap;
        }
        resources[resCount++] = r;
        return true;
    }

    Resource* findResourceMutable(int id) const {
        for (int i = 0; i < resCount; i++) {
            if (resources[i]->getId() == id) return resources[i];
        }
        return nullptr;
    }

    TaskForce* findTaskForceMutable(int id) const {
        for (int i = 0; i < tfCount; i++) {
            if (taskForces[i]->getId() == id) return taskForces[i];
        }
        return nullptr;
    }

    Deployment* findDeploymentMutable(int id) const {
        for (int i = 0; i < depCount; i++) {
            if (deployments[i]->getId() == id) return deployments[i];
        }
        return nullptr;
    }

    static bool isResponder(ResourceKind k) {
        return k == MEDIC || k == ENGINEER;
    }

    static bool isVehicle(ResourceKind k) {
        return k == AMBULANCE || k == TRUCK;
    }

    // Core validation logic shared by evaluate() and commit()
    PlanResult runEvaluation(int incidentId, const PhaseRequest* requests, int count,
        CandidateUsage*& outUsages, int& outUsageCount) const {
        outUsages = nullptr;
        outUsageCount = 0;

        PlanResult res;
        res.code = BAD_INPUT;
        res.cost = 0;
        res.resourceId = -1;
        res.phaseIndex = -1;

        const Incident* inc = getIncident(incidentId);
        if (inc == nullptr || inc->phaseCount() == 0 ||
            requests == nullptr || count != inc->phaseCount()) {
            return res;
        }

        // 1. BAD_INPUT: check earliest invalid request (missing taskForce or bad start)
        for (int i = 0; i < count; i++) {
            if (getTaskForce(requests[i].taskForceId) == nullptr ||
                requests[i].start < 0 || requests[i].start > 1000000) {
                res.code = BAD_INPUT;
                res.phaseIndex = i;
                return res;
            }
        }

        // 2. BAD_COVERAGE: check nonempty roster, capacities, and seats per phase
        for (int i = 0; i < count; i++) {
            const TaskForce* tf = getTaskForce(requests[i].taskForceId);
            const Phase* ph = inc->phase(i);

            if (tf->count() == 0) {
                res.code = BAD_COVERAGE;
                res.phaseIndex = i;
                return res;
            }

            int medTotal = 0;
            int engTotal = 0;
            int patTotal = 0;
            int cargoTotal = 0;
            int seatTotal = 0;
            int responderCount = 0;

            for (int m = 0; m < tf->count(); m++) {
                const Resource* r = tf->member(m);
                ResourceKind k = r->getKind();
                if (isResponder(k)) {
                    responderCount++;
                    const Responder* resp = static_cast<const Responder*>(r);
                    if (resp->getQualification() >= ph->minQualification) {
                        if (k == MEDIC) {
                            medTotal += static_cast<const Medic*>(r)->getTreatment();
                        }
                        else {
                            engTotal += static_cast<const Engineer*>(r)->getEngineering();
                        }
                    }
                }
                else {
                    const Vehicle* veh = static_cast<const Vehicle*>(r);
                    seatTotal += veh->getSeats();
                    if (k == AMBULANCE) {
                        patTotal += static_cast<const Ambulance*>(r)->getPatients();
                    }
                    else {
                        cargoTotal += static_cast<const TransportTruck*>(r)->getCargo();
                    }
                }
            }

            if (medTotal < ph->medical || engTotal < ph->engineering ||
                patTotal < ph->patients || cargoTotal < ph->cargo ||
                seatTotal < responderCount) {
                res.code = BAD_COVERAGE;
                res.phaseIndex = i;
                return res;
            }
        }

        // 3. BAD_WINDOW: check incident bounds and sequential non-overlap
        int prevEnd = -1;
        for (int i = 0; i < count; i++) {
            const Phase* ph = inc->phase(i);
            int start = requests[i].start;
            int end = start + ph->duration;
            if (start < inc->getOpen() || end > inc->getClose() || (i > 0 && start < prevEnd)) {
                res.code = BAD_WINDOW;
                res.phaseIndex = i;
                return res;
            }
            prevEnd = end;
        }

        // Collect distinct participating resources and merge their intervals [first, last)
        int maxPossible = 0;
        for (int i = 0; i < count; i++) {
            maxPossible += getTaskForce(requests[i].taskForceId)->count();
        }
        CandidateUsage* usages = new CandidateUsage[maxPossible];
        int uCount = 0;

        for (int i = 0; i < count; i++) {
            TaskForce* tf = findTaskForceMutable(requests[i].taskForceId);
            const Phase* ph = inc->phase(i);
            int start = requests[i].start;
            int end = start + ph->duration;

            for (int m = 0; m < tf->memberCount; m++) {
                Resource* r = tf->members[m];
                int found = -1;
                for (int u = 0; u < uCount; u++) {
                    if (usages[u].res->getId() == r->getId()) {
                        found = u;
                        break;
                    }
                }
                if (found == -1) {
                    usages[uCount].res = r;
                    usages[uCount].firstStart = start;
                    usages[uCount].lastEnd = end;
                    uCount++;
                }
                else {
                    if (start < usages[found].firstStart) usages[found].firstStart = start;
                    if (end > usages[found].lastEnd) usages[found].lastEnd = end;
                }
            }
        }

        // Compute full reserved intervals including vehicle preparation
        for (int u = 0; u < uCount; u++) {
            Resource* r = usages[u].res;
            if (isVehicle(r->getKind())) {
                int prep = static_cast<const Vehicle*>(r)->getPreparation();
                usages[u].reservedStart = usages[u].firstStart - prep;
            }
            else {
                usages[u].reservedStart = usages[u].firstStart;
            }
            usages[u].reservedEnd = usages[u].lastEnd;
            int mins = usages[u].reservedEnd - usages[u].reservedStart;
            usages[u].cost = (1LL * mins * r->getRate() + 59) / 60;
        }

        // 4. BAD_RESOURCE: report smallest failing resource ID
        int badResId = -1;
        for (int u = 0; u < uCount; u++) {
            Resource* r = usages[u].res;
            bool failed = false;
            if (!r->isValid() || !r->isServiceable()) {
                failed = true;
            }
            else if (usages[u].reservedStart < 0) {
                failed = true; // Preparation starts before minute 0
            }
            else if (isResponder(r->getKind())) {
                int maxW = static_cast<const Responder*>(r)->getMaxWork();
                int len = usages[u].reservedEnd - usages[u].reservedStart;
                if (len > maxW) failed = true;
            }
            if (failed) {
                if (badResId == -1 || r->getId() < badResId) {
                    badResId = r->getId();
                }
            }
        }
        if (badResId != -1) {
            delete[] usages;
            res.code = BAD_RESOURCE;
            res.resourceId = badResId;
            return res;
        }

        // 5. CONFLICT: check overlap with COMMITTED and EXECUTED deployments
        int conflictResId = -1;
        for (int u = 0; u < uCount; u++) {
            int rId = usages[u].res->getId();
            int s1 = usages[u].reservedStart;
            int e1 = usages[u].reservedEnd;

            bool hasConflict = false;
            for (int d = 0; d < depCount && !hasConflict; d++) {
                Deployment* dep = deployments[d];
                if (dep->state == CANCELLED) continue;
                for (int k = 0; k < dep->numResources; k++) {
                    if (dep->reservations[k].resourceId == rId) {
                        int s2 = dep->reservations[k].startMinute;
                        int e2 = dep->reservations[k].endMinute;
                        // Intervals [s1, e1) and [s2, e2) overlap iff s1 < e2 && s2 < e1
                        if (s1 < e2 && s2 < e1) {
                            hasConflict = true;
                            break;
                        }
                    }
                }
            }
            if (hasConflict) {
                if (conflictResId == -1 || rId < conflictResId) {
                    conflictResId = rId;
                }
            }
        }
        if (conflictResId != -1) {
            delete[] usages;
            res.code = CONFLICT;
            res.resourceId = conflictResId;
            return res;
        }

        // 6. OVER_BUDGET: candidate cost + active deployments for same incident <= budget
        long long candidateCost = 0;
        for (int u = 0; u < uCount; u++) {
            candidateCost += usages[u].cost;
        }
        long long existingCost = 0;
        for (int d = 0; d < depCount; d++) {
            if (deployments[d]->incidentId == incidentId &&
                deployments[d]->state != CANCELLED) {
                existingCost += deployments[d]->cost;
            }
        }
        if (candidateCost + existingCost > inc->getBudget()) {
            delete[] usages;
            res.code = OVER_BUDGET;
            return res;
        }

        outUsages = usages;
        outUsageCount = uCount;
        res.code = PLAN_OK;
        res.cost = candidateCost;
        res.resourceId = -1;
        res.phaseIndex = -1;
        return res;
    }

public:
    Centre() {
        resources = nullptr;
        resCount = 0;
        resCapacity = 0;

        taskForces = nullptr;
        tfCount = 0;
        tfCapacity = 0;

        incidents = nullptr;
        incCount = 0;
        incCapacity = 0;

        deployments = nullptr;
        depCount = 0;
        depCapacity = 0;
    }

    ~Centre() {
        for (int i = 0; i < tfCount; i++) delete taskForces[i];
        delete[] taskForces;

        for (int i = 0; i < incCount; i++) delete incidents[i];
        delete[] incidents;

        for (int i = 0; i < depCount; i++) delete deployments[i];
        delete[] deployments;

        // Centre borrows resources; never delete them
        delete[] resources;
    }

    bool registerResource(Medic* r) { return addResourceCommon(r); }
    bool registerResource(Engineer* r) { return addResourceCommon(r); }
    bool registerResource(Ambulance* r) { return addResourceCommon(r); }
    bool registerResource(TransportTruck* r) { return addResourceCommon(r); }

    const Resource* getResource(int id) const {
        return findResourceMutable(id);
    }

    bool addTaskForce(int id, const string& name) {
        if (id < 1 || id > 1000000 || name.empty()) return false;
        if (getTaskForce(id) != nullptr) return false;

        if (tfCount == tfCapacity) {
            int newCap = (tfCapacity == 0) ? 2 : tfCapacity * 2;
            TaskForce** newArr = new TaskForce * [newCap];
            for (int i = 0; i < tfCount; i++) newArr[i] = taskForces[i];
            delete[] taskForces;
            taskForces = newArr;
            tfCapacity = newCap;
        }
        taskForces[tfCount++] = new TaskForce(id, name);
        return true;
    }

    bool addMember(int forceId, int resourceId) {
        TaskForce* tf = findTaskForceMutable(forceId);
        Resource* r = findResourceMutable(resourceId);
        if (tf == nullptr || r == nullptr) return false;
        return tf->addResourcePointer(r);
    }

    bool removeMember(int forceId, int resourceId) {
        TaskForce* tf = findTaskForceMutable(forceId);
        if (tf == nullptr) return false;
        return tf->removeResourceById(resourceId);
    }

    const TaskForce* getTaskForce(int id) const {
        return findTaskForceMutable(id);
    }

    bool addIncident(const Incident& incident) {
        if (!incident.valid) return false;
        if (getIncident(incident.getId()) != nullptr) return false;

        if (incCount == incCapacity) {
            int newCap = (incCapacity == 0) ? 2 : incCapacity * 2;
            Incident** newArr = new Incident * [newCap];
            for (int i = 0; i < incCount; i++) newArr[i] = incidents[i];
            delete[] incidents;
            incidents = newArr;
            incCapacity = newCap;
        }
        incidents[incCount++] = new Incident(incident);
        return true;
    }

    const Incident* getIncident(int id) const {
        for (int i = 0; i < incCount; i++) {
            if (incidents[i]->getId() == id) return incidents[i];
        }
        return nullptr;
    }

    PlanResult evaluate(int incidentId, const PhaseRequest* requests, int count) const {
        CandidateUsage* usages = nullptr;
        int usageCount = 0;
        PlanResult result = runEvaluation(incidentId, requests, count, usages, usageCount);
        delete[] usages;
        return result;
    }

    int commit(int incidentId, const PhaseRequest* requests, int count, PlanResult& result) {
        CandidateUsage* usages = nullptr;
        int usageCount = 0;
        result = runEvaluation(incidentId, requests, count, usages, usageCount);
        if (result.code != PLAN_OK) {
            delete[] usages;
            return -1;
        }

        const Incident* inc = getIncident(incidentId);
        int newDepId = depCount + 1;
        Deployment* dep = new Deployment(newDepId, incidentId, inc->getName(),
            result.cost, count, usageCount);

        for (int i = 0; i < count; i++) {
            TaskForce* tf = findTaskForceMutable(requests[i].taskForceId);
            const Phase* ph = inc->phase(i);
            dep->savedPhases[i].taskForceId = tf->getId();
            dep->savedPhases[i].start = requests[i].start;
            dep->savedPhases[i].end = requests[i].start + ph->duration;
            dep->savedPhases[i].memberCount = tf->memberCount;
            if (tf->memberCount > 0) {
                dep->savedPhases[i].members = new Resource * [tf->memberCount];
                for (int m = 0; m < tf->memberCount; m++) {
                    dep->savedPhases[i].members[m] = tf->members[m];
                }
            }
        }

        for (int u = 0; u < usageCount; u++) {
            dep->reservations[u].ptr = usages[u].res;
            dep->reservations[u].resourceId = usages[u].res->getId();
            dep->reservations[u].resourceName = usages[u].res->getName();
            dep->reservations[u].startMinute = usages[u].reservedStart;
            dep->reservations[u].endMinute = usages[u].reservedEnd;
        }
        delete[] usages;

        if (depCount == depCapacity) {
            int newCap = (depCapacity == 0) ? 2 : depCapacity * 2;
            Deployment** newArr = new Deployment * [newCap];
            for (int i = 0; i < depCount; i++) newArr[i] = deployments[i];
            delete[] deployments;
            deployments = newArr;
            depCapacity = newCap;
        }
        deployments[depCount++] = dep;
        return newDepId;
    }

    const Deployment* getDeployment(int id) const {
        return findDeploymentMutable(id);
    }

    bool cancel(int deploymentId) {
        Deployment* dep = findDeploymentMutable(deploymentId);
        if (dep == nullptr || dep->state != COMMITTED) return false;

        dep->state = CANCELLED;
        for (int i = 0; i < dep->numResources; i++) {
            dep->reservations[i].ptr = nullptr;
        }
        for (int i = 0; i < dep->numPhases; i++) {
            for (int j = 0; j < dep->savedPhases[i].memberCount; j++) {
                dep->savedPhases[i].members[j] = nullptr;
            }
        }
        return true;
    }

    PlanCode execute(int deploymentId) {
        Deployment* dep = findDeploymentMutable(deploymentId);
        if (dep == nullptr || dep->state != COMMITTED) {
            return BAD_INPUT;
        }

        // Recheck current availability of all saved resources
        for (int i = 0; i < dep->numResources; i++) {
            Resource* r = dep->reservations[i].ptr;
            if (r == nullptr || !r->isValid() || !r->isServiceable()) {
                return BAD_RESOURCE;
            }
        }

        // Compute wear deltas before modifying any resource
        int* wearDeltas = new int[dep->numResources];
        for (int i = 0; i < dep->numResources; i++) {
            Resource* r = dep->reservations[i].ptr;
            int mins = dep->reservations[i].endMinute - dep->reservations[i].startMinute;
            if (isResponder(r->getKind())) {
                wearDeltas[i] = (mins + 29) / 30;
            }
            else {
                wearDeltas[i] = (mins + 59) / 60;
            }
        }

        // Apply wear once and transition state to EXECUTED
        for (int i = 0; i < dep->numResources; i++) {
            Resource* r = dep->reservations[i].ptr;
            r->wear += wearDeltas[i];
            if (r->wear > 100) r->wear = 100;
        }
        delete[] wearDeltas;

        dep->state = EXECUTED;
        return PLAN_OK;
    }

    int deploymentCount() const { return depCount; }

    void printDeployment(int id) const {
        const Deployment* dep = getDeployment(id);
        if (dep == nullptr) return;

        string stateStr = "COMMITTED";
        if (dep->state == EXECUTED) stateStr = "EXECUTED";
        else if (dep->state == CANCELLED) stateStr = "CANCELLED";

        cout << "Deployment: " << dep->id
            << " | Incident: " << dep->incidentName
            << " | Status: " << stateStr << "\n";
        cout << "Phases: " << dep->numPhases
            << " | Total cost: " << dep->cost << "\n";
        cout << "Resource ID | Name | Reserved from | Reserved until\n";
        for (int i = 0; i < dep->numResources; i++) {
            cout << dep->reservations[i].resourceId << " | "
                << dep->reservations[i].resourceName << " | "
                << dep->reservations[i].startMinute << " | "
                << dep->reservations[i].endMinute << "\n";
        }
    }
};