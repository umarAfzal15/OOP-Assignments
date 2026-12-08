// only allowed headers: <iostream>, <cstring>, <cstdint>, <cstdio>
#include <iostream>
#include <cstring>
#include <cstdint>
#include <cstdio>
using namespace std;

class Cell {
public:
    class Chromosome { // nested class
    public:
        struct Gene { // nested struct, public data
            char allele;
            int locus;
            Gene(); // allele '?', locus -1
            Gene(char allele, int locus);
            bool isDominant() const; // upper-case letter
            char trait() const; // the upper-case form of the letter
            Gene& flipCase(); // 'a' <-> 'A', returns *this
        };
        Chromosome(); // empty chromosome
        // genes start as Gene(); telomere clamped to 0..50
        Chromosome(int id, int geneCount, int telomere);
        Chromosome(const Chromosome& other);
        ~Chromosome();
        int getId() const;
        int getGeneCount() const;
        int getTelomere() const;
        void setTelomere(int t); // clamps to 0..50
        bool senescent() const; // telomere <= 0
        // telomere -= amount, result clamped to 0..50, returns *this
        Chromosome& shorten(int amount);
        // bad locus: undefined (callers must not do it)
        Gene& gene(int locus);
        const Gene& gene(int locus) const;
        static int live(); // chromosomes currently alive
    private:
        Chromosome& operator=(const Chromosome&); // declared, never defined
        int id;
        int geneCount;
        int telomere;
        Gene* genes;
        static int liveCount;
    };
    // invalid cell, species "UNKNOWN"
    Cell();
    Cell(const char* species, int ploidy, int chromosomes, int genesPerChromosome,
        int telomere, const char* genome);
    // telomere defaults to 12
    Cell(const char* species, int ploidy, int chromosomes, int genesPerChromosome,
        const char* genome);
    Cell(const Cell& other);
    ~Cell();
    bool isValid() const;
    const char* getSpecies() const;
    int getPloidy() const;
    int getChromosomeCount() const;
    int getGenesPerChromosome() const;
    // -1 for a bad index or invalid cell
    int getTelomere(int chromosome) const;
    // clamps to 0..50, false on bad index
    bool setTelomere(int chromosome, int value);
    // valid index on a valid cell only (see 3.1)
    Chromosome& getChromosome(int index);
    const Chromosome& getChromosome(int index) const;
    // new[]'d, caller delete[]s
    char* genomeString() const;
    char phenotype(int pair, int locus) const;
    int totalLoci() const;
    int dominantCount() const;
    double dominantRatio() const;
    int countAllele(char allele) const; // whole cell
    int countAllele(char allele, int chromosome) const; // one chromosome
    bool sameGenome(const Cell& other) const;
    // uses the shared seed
    Cell& irradiate(int bp);
    Cell& irradiate(int bp, uint64_t seed); // uses a private seed
    // shared seed, shared error rate
    Cell* mitosis();
    // private seed, given rate
    Cell* mitosis(uint64_t seed, int bp);
    Cell** meiosis(int& produced) const; // shared seed
    Cell** meiosis(int& produced, uint64_t seed) const; // private seed
    static Cell* fertilize(const Cell& father, const Cell& mother);
    void print() const;
    static void setSeed(uint64_t s);
    static uint64_t getSeed();
    // clamp 0..10000, default 100
    static void setCopyErrorRate(int bp);
    static int getCopyErrorRate();
    // clamp 0..100, default 50
    static void setCrossoverPercent(int p);
    static int getCrossoverPercent();
    static int getLiveCells();
    static int getTotalCreated();
    static int getTotalMutations();
    static int getTotalCrossovers();
    static int getRefusedDivisions();
    static void resetStatistics();
private:
    // declared, never defined
    Cell& operator=(const Cell&);

    static constexpr int MAX_TELOMERE = 50;
    static constexpr int MAX_CHROMOSOMES = 16;
    static constexpr int MAX_GENES = 12;
    static constexpr int MAX_SPECIES_LENGTH = 20;
    static constexpr int DEFAULT_TELOMERE = 12;

    char* const species;
    int ploidy;
    int chromosomes;
    int genesPerChromosome;
    bool valid;
    Chromosome** chromosomeList;

    static int liveCells;
    static int totalCreated;
    static int totalMutations;
    static int totalCrossovers;
    static int refusedDivisions;
    static uint64_t sharedSeed;
    static int copyErrorRate;
    static int crossoverPercent;

    static char* copyName(const char* text);
    static bool isInputValid(const char* speciesName, int ploidyValue, int chromosomeNumber,
        int genesNumber, int telomereValue, const char* genomeText);
    static bool isLetter(char ch);
    static char lowerLetter(char ch);
    static int clampNumber(int value, int low, int high);
    static uint64_t nextDraw(uint64_t& state);
    void copyErrorPass(uint64_t& state, int bp);
    Cell* divide(uint64_t& state, int bp);
    Cell** makeGametes(int& produced, uint64_t& state) const;
};

int Cell::Chromosome::liveCount = 0;

int Cell::liveCells = 0;
int Cell::totalCreated = 0;
int Cell::totalMutations = 0;
int Cell::totalCrossovers = 0;
int Cell::refusedDivisions = 0;
uint64_t Cell::sharedSeed = 0;
int Cell::copyErrorRate = 100;
int Cell::crossoverPercent = 50;

// ---------------------------------------------------------------- Gene

Cell::Chromosome::Gene::Gene()
{
    allele = '?';
    locus = -1;
}

Cell::Chromosome::Gene::Gene(char allele, int locus)
{
    this->allele = allele;
    this->locus = locus;
}

bool Cell::Chromosome::Gene::isDominant() const
{
    if (allele >= 'A' && allele <= 'Z') {
        return true;
    }
    else {
        return false;
    }
}

char Cell::Chromosome::Gene::trait() const
{
    if (allele >= 'a' && allele <= 'z') {
        return allele - 32;
    }
    else {
        return allele;
    }
}

Cell::Chromosome::Gene& Cell::Chromosome::Gene::flipCase()
{
    if (allele >= 'a' && allele <= 'z') {
        allele = allele - 32;
    }
    else if (allele >= 'A' && allele <= 'Z') {
        allele = allele + 32;
    }
    return *this;
}

// ---------------------------------------------------------------- Chromosome

Cell::Chromosome::Chromosome()
{
    this->id = 0;
    this->geneCount = 0;
    this->telomere = 0;
    this->genes = nullptr;
    liveCount++;
}

Cell::Chromosome::Chromosome(int id, int geneCount, int telomere)
{
    this->id = id;
    this->geneCount = geneCount;
    this->telomere = Cell::clampNumber(telomere, 0, Cell::MAX_TELOMERE);
    if (geneCount > 0) {
        this->genes = new Gene[geneCount];
    }
    else {
        this->genes = nullptr;
    }
    liveCount++;
}

Cell::Chromosome::Chromosome(const Chromosome& other)
{
    this->id = other.id;
    this->geneCount = other.geneCount;
    this->telomere = other.telomere;
    if (other.geneCount > 0) {
        this->genes = new Gene[other.geneCount];
        for (int i = 0; i < other.geneCount; i++) {
            this->genes[i] = other.genes[i];
        }
    }
    else {
        this->genes = nullptr;
    }
    liveCount++;
}

Cell::Chromosome::~Chromosome()
{
    delete[] genes;
    liveCount--;
}

int Cell::Chromosome::getId() const
{
    return id;
}

int Cell::Chromosome::getGeneCount() const
{
    return geneCount;
}

int Cell::Chromosome::getTelomere() const
{
    return telomere;
}

void Cell::Chromosome::setTelomere(int t)
{
    telomere = Cell::clampNumber(t, 0, Cell::MAX_TELOMERE);
}

bool Cell::Chromosome::senescent() const
{
    if (telomere <= 0) {
        return true;
    }
    else {
        return false;
    }
}

Cell::Chromosome& Cell::Chromosome::shorten(int amount)
{
    telomere = Cell::clampNumber(telomere - amount, 0, Cell::MAX_TELOMERE);
    return *this;
}

Cell::Chromosome::Gene& Cell::Chromosome::gene(int locus)
{
    return genes[locus];
}

const Cell::Chromosome::Gene& Cell::Chromosome::gene(int locus) const
{
    return genes[locus];
}

int Cell::Chromosome::live()
{
    return liveCount;
}

// ---------------------------------------------------------------- Cell helpers

char* Cell::copyName(const char* text)
{
    if (text == nullptr) {
        text = "UNKNOWN";
    }
    char* result = new char[strlen(text) + 1];
    strcpy(result, text);
    return result;
}

bool Cell::isLetter(char ch)
{
    if (ch >= 'A' && ch <= 'Z') {
        return true;
    }
    else if (ch >= 'a' && ch <= 'z') {
        return true;
    }
    else {
        return false;
    }
}

char Cell::lowerLetter(char ch)
{
    if (ch >= 'A' && ch <= 'Z') {
        return ch + 32;
    }
    else {
        return ch;
    }
}

int Cell::clampNumber(int value, int low, int high)
{
    if (value < low) {
        return low;
    }
    else if (value > high) {
        return high;
    }
    else {
        return value;
    }
}

uint64_t Cell::nextDraw(uint64_t& state)
{
    state = state * 6364136223846793005ULL + 1442695040888963407ULL;
    return state;
}

bool Cell::isInputValid(const char* speciesName, int ploidyValue, int chromosomeNumber,
    int genesNumber, int telomereValue, const char* genomeText)
{
    if (speciesName == nullptr) {
        return false;
    }
    int nameLength = (int)strlen(speciesName);
    if (nameLength < 1 || nameLength > MAX_SPECIES_LENGTH) {
        return false;
    }
    for (int i = 0; i < nameLength; i++) {
        char ch = speciesName[i];
        bool okChar = false;
        if (ch >= 'A' && ch <= 'Z') {
            okChar = true;
        }
        else if (ch >= 'a' && ch <= 'z') {
            okChar = true;
        }
        else if (ch >= '0' && ch <= '9') {
            okChar = true;
        }
        else if (ch == '_') {
            okChar = true;
        }
        if (okChar == false) {
            return false;
        }
    }
    if (ploidyValue != 1 && ploidyValue != 2) {
        return false;
    }
    if (chromosomeNumber < 1 || chromosomeNumber > MAX_CHROMOSOMES) {
        return false;
    }
    if (ploidyValue == 2 && chromosomeNumber % 2 != 0) {
        return false;
    }
    if (genesNumber < 1 || genesNumber > MAX_GENES) {
        return false;
    }
    if (telomereValue < 0 || telomereValue > MAX_TELOMERE) {
        return false;
    }
    if (genomeText == nullptr) {
        return false;
    }
    int expected = chromosomeNumber * genesNumber;
    if ((int)strlen(genomeText) != expected) {
        return false;
    }
    for (int i = 0; i < expected; i++) {
        if (isLetter(genomeText[i]) == false) {
            return false;
        }
    }
    if (ploidyValue == 2) {
        for (int p = 0; p < chromosomeNumber / 2; p++) {
            for (int j = 0; j < genesNumber; j++) {
                char first = genomeText[(2 * p) * genesNumber + j];
                char second = genomeText[(2 * p + 1) * genesNumber + j];
                if (lowerLetter(first) != lowerLetter(second)) {
                    return false;
                }
            }
        }
    }
    return true;
}

// ---------------------------------------------------------------- Cell constructors

Cell::Cell() : species(copyName("UNKNOWN"))
{
    this->ploidy = 0;
    this->chromosomes = 0;
    this->genesPerChromosome = 0;
    this->valid = false;
    this->chromosomeList = nullptr;
    liveCells++;
}

Cell::Cell(const char* species, int ploidy, int chromosomes, int genesPerChromosome,
    int telomere, const char* genome) : species(copyName(species))
{
    this->ploidy = 0;
    this->chromosomes = 0;
    this->genesPerChromosome = 0;
    this->valid = false;
    this->chromosomeList = nullptr;

    if (isInputValid(species, ploidy, chromosomes, genesPerChromosome, telomere, genome) == true) {
        this->valid = true;
        this->ploidy = ploidy;
        this->chromosomes = chromosomes;
        this->genesPerChromosome = genesPerChromosome;
        this->chromosomeList = new Chromosome * [chromosomes];
        for (int i = 0; i < chromosomes; i++) {
            this->chromosomeList[i] = new Chromosome(i, genesPerChromosome, telomere);
            for (int j = 0; j < genesPerChromosome; j++) {
                this->chromosomeList[i]->gene(j).allele = genome[i * genesPerChromosome + j];
                this->chromosomeList[i]->gene(j).locus = j;
            }
        }
    }
    liveCells++;
    totalCreated++;
}

Cell::Cell(const char* species, int ploidy, int chromosomes, int genesPerChromosome,
    const char* genome)
    : Cell(species, ploidy, chromosomes, genesPerChromosome, DEFAULT_TELOMERE, genome)
{
}

Cell::Cell(const Cell& other) : species(copyName(other.species))
{
    this->ploidy = other.ploidy;
    this->chromosomes = other.chromosomes;
    this->genesPerChromosome = other.genesPerChromosome;
    this->valid = other.valid;
    this->chromosomeList = nullptr;
    if (other.chromosomes > 0) {
        this->chromosomeList = new Chromosome * [other.chromosomes];
        for (int i = 0; i < other.chromosomes; i++) {
            this->chromosomeList[i] = new Chromosome(*other.chromosomeList[i]);
        }
    }
    liveCells++;
    totalCreated++;
}

Cell::~Cell()
{
    for (int i = 0; i < chromosomes; i++) {
        delete chromosomeList[i];
    }
    delete[] chromosomeList;
    delete[] species;
    liveCells--;
}

// ---------------------------------------------------------------- Cell getters

bool Cell::isValid() const
{
    return valid;
}

const char* Cell::getSpecies() const
{
    return species;
}

int Cell::getPloidy() const
{
    return ploidy;
}

int Cell::getChromosomeCount() const
{
    return chromosomes;
}

int Cell::getGenesPerChromosome() const
{
    return genesPerChromosome;
}

int Cell::getTelomere(int chromosome) const
{
    if (valid == false || chromosome < 0 || chromosome >= chromosomes) {
        return -1;
    }
    return chromosomeList[chromosome]->getTelomere();
}

bool Cell::setTelomere(int chromosome, int value)
{
    if (valid == false || chromosome < 0 || chromosome >= chromosomes) {
        return false;
    }
    chromosomeList[chromosome]->setTelomere(value);
    return true;
}

Cell::Chromosome& Cell::getChromosome(int index)
{
    return *chromosomeList[index];
}

const Cell::Chromosome& Cell::getChromosome(int index) const
{
    return *chromosomeList[index];
}

char* Cell::genomeString() const
{
    if (valid == false) {
        char* notAvailable = new char[4];
        strcpy(notAvailable, "N/A");
        return notAvailable;
    }
    int length = chromosomes * genesPerChromosome + (chromosomes - 1);
    char* text = new char[length + 1];
    int pos = 0;
    for (int i = 0; i < chromosomes; i++) {
        if (i > 0) {
            text[pos] = '-';
            pos++;
        }
        for (int j = 0; j < genesPerChromosome; j++) {
            text[pos] = chromosomeList[i]->gene(j).allele;
            pos++;
        }
    }
    text[pos] = '\0';
    return text;
}

// ---------------------------------------------------------------- Cell queries

char Cell::phenotype(int pair, int locus) const
{
    if (valid == false) {
        return '?';
    }
    if (locus < 0 || locus >= genesPerChromosome) {
        return '?';
    }
    if (ploidy == 2) {
        if (pair < 0 || pair >= chromosomes / 2) {
            return '?';
        }
        const Chromosome::Gene& first = chromosomeList[2 * pair]->gene(locus);
        const Chromosome::Gene& second = chromosomeList[2 * pair + 1]->gene(locus);
        if (first.isDominant() == true || second.isDominant() == true) {
            return first.trait();
        }
        else {
            return first.allele;
        }
    }
    else {
        if (pair < 0 || pair >= chromosomes) {
            return '?';
        }
        return chromosomeList[pair]->gene(locus).allele;
    }
}

int Cell::totalLoci() const
{
    if (valid == false) {
        return 0;
    }
    if (ploidy == 2) {
        return (chromosomes / 2) * genesPerChromosome;
    }
    else {
        return chromosomes * genesPerChromosome;
    }
}

int Cell::dominantCount() const
{
    if (valid == false) {
        return 0;
    }
    int pairs = chromosomes;
    if (ploidy == 2) {
        pairs = chromosomes / 2;
    }
    int total = 0;
    for (int i = 0; i < pairs; i++) {
        for (int j = 0; j < genesPerChromosome; j++) {
            char shown = phenotype(i, j);
            if (shown >= 'A' && shown <= 'Z') {
                total++;
            }
        }
    }
    return total;
}

double Cell::dominantRatio() const
{
    int loci = totalLoci();
    if (loci == 0) {
        return 0.0;
    }
    return (double)dominantCount() / (double)loci;
}

int Cell::countAllele(char allele) const
{
    if (valid == false) {
        return 0;
    }
    int total = 0;
    for (int i = 0; i < chromosomes; i++) {
        for (int j = 0; j < genesPerChromosome; j++) {
            if (chromosomeList[i]->gene(j).allele == allele) {
                total++;
            }
        }
    }
    return total;
}

int Cell::countAllele(char allele, int chromosome) const
{
    if (valid == false || chromosome < 0 || chromosome >= chromosomes) {
        return 0;
    }
    int total = 0;
    for (int j = 0; j < genesPerChromosome; j++) {
        if (chromosomeList[chromosome]->gene(j).allele == allele) {
            total++;
        }
    }
    return total;
}

bool Cell::sameGenome(const Cell& other) const
{
    if (valid == false || other.valid == false) {
        return false;
    }
    if (strcmp(species, other.species) != 0) {
        return false;
    }
    if (ploidy != other.ploidy) {
        return false;
    }
    if (chromosomes != other.chromosomes || genesPerChromosome != other.genesPerChromosome) {
        return false;
    }
    for (int i = 0; i < chromosomes; i++) {
        for (int j = 0; j < genesPerChromosome; j++) {
            if (chromosomeList[i]->gene(j).allele != other.chromosomeList[i]->gene(j).allele) {
                return false;
            }
        }
    }
    return true;
}

// ---------------------------------------------------------------- random copy errors

void Cell::copyErrorPass(uint64_t& state, int bp)
{
    if (valid == false) {
        return;
    }
    for (int i = 0; i < chromosomes; i++) {
        for (int j = 0; j < genesPerChromosome; j++) {
            uint64_t d = nextDraw(state);
            if (((d >> 33) % 10000) < (uint64_t)bp) {
                chromosomeList[i]->gene(j).flipCase();
                totalMutations++;
            }
        }
    }
}

Cell& Cell::irradiate(int bp)
{
    bp = clampNumber(bp, 0, 10000);
    copyErrorPass(sharedSeed, bp);
    return *this;
}

Cell& Cell::irradiate(int bp, uint64_t seed)
{
    bp = clampNumber(bp, 0, 10000);
    uint64_t state = seed;
    copyErrorPass(state, bp);
    return *this;
}

// ---------------------------------------------------------------- mitosis

Cell* Cell::divide(uint64_t& state, int bp)
{
    if (valid == false) {
        return new Cell();
    }
    bool tooOld = false;
    for (int i = 0; i < chromosomes; i++) {
        if (chromosomeList[i]->senescent() == true) {
            tooOld = true;
            break;
        }
    }
    if (tooOld == true) {
        refusedDivisions++;
        return new Cell();
    }
    for (int i = 0; i < chromosomes; i++) {
        chromosomeList[i]->shorten(2);
    }
    Cell* daughter = new Cell(*this);
    daughter->copyErrorPass(state, bp);
    return daughter;
}

Cell* Cell::mitosis()
{
    return divide(sharedSeed, copyErrorRate);
}

Cell* Cell::mitosis(uint64_t seed, int bp)
{
    uint64_t state = seed;
    return divide(state, clampNumber(bp, 0, 10000));
}

// ---------------------------------------------------------------- meiosis

Cell** Cell::makeGametes(int& produced, uint64_t& state) const
{
    produced = 0;
    if (valid == false || ploidy != 2) {
        return nullptr;
    }
    bool tooOld = false;
    for (int i = 0; i < chromosomes; i++) {
        if (chromosomeList[i]->senescent() == true) {
            tooOld = true;
            break;
        }
    }
    if (tooOld == true) {
        refusedDivisions++;
        return nullptr;
    }

    int pairs = chromosomes / 2;
    int g = genesPerChromosome;

    char* work = new char[chromosomes * g];
    for (int i = 0; i < chromosomes; i++) {
        for (int j = 0; j < g; j++) {
            work[i * g + j] = chromosomeList[i]->gene(j).allele;
        }
    }

    for (int p = 0; p < pairs; p++) {
        uint64_t d = nextDraw(state);
        if (g >= 2 && ((d >> 33) % 100) < (uint64_t)crossoverPercent) {
            int cp = 1 + (int)((d >> 20) % (uint64_t)(g - 1));
            for (int j = cp; j < g; j++) {
                char temp = work[(2 * p) * g + j];
                work[(2 * p) * g + j] = work[(2 * p + 1) * g + j];
                work[(2 * p + 1) * g + j] = temp;
            }
            totalCrossovers++;
        }
    }

    int* poleOne = new int[pairs];
    int* poleTwo = new int[pairs];
    for (int p = 0; p < pairs; p++) {
        uint64_t d = nextDraw(state);
        if (((d >> 40) & 1) == 0) {
            poleOne[p] = 2 * p;
            poleTwo[p] = 2 * p + 1;
        }
        else {
            poleOne[p] = 2 * p + 1;
            poleTwo[p] = 2 * p;
        }
    }

    char* genomeOne = new char[pairs * g + 1];
    char* genomeTwo = new char[pairs * g + 1];
    for (int p = 0; p < pairs; p++) {
        for (int j = 0; j < g; j++) {
            genomeOne[p * g + j] = work[poleOne[p] * g + j];
            genomeTwo[p * g + j] = work[poleTwo[p] * g + j];
        }
    }
    genomeOne[pairs * g] = '\0';
    genomeTwo[pairs * g] = '\0';

    Cell** gametes = new Cell * [4];
    gametes[0] = new Cell(species, 1, pairs, g, DEFAULT_TELOMERE, genomeOne);
    gametes[1] = new Cell(species, 1, pairs, g, DEFAULT_TELOMERE, genomeOne);
    gametes[2] = new Cell(species, 1, pairs, g, DEFAULT_TELOMERE, genomeTwo);
    gametes[3] = new Cell(species, 1, pairs, g, DEFAULT_TELOMERE, genomeTwo);

    for (int k = 0; k < 4; k++) {
        for (int p = 0; p < pairs; p++) {
            int source;
            if (k < 2) {
                source = poleOne[p];
            }
            else {
                source = poleTwo[p];
            }
            int newTelomere = chromosomeList[source]->getTelomere() - 1;
            if (newTelomere < 0) {
                newTelomere = 0;
            }
            gametes[k]->setTelomere(p, newTelomere);
        }
    }

    for (int k = 0; k < 4; k++) {
        gametes[k]->copyErrorPass(state, copyErrorRate);
    }

    delete[] work;
    delete[] poleOne;
    delete[] poleTwo;
    delete[] genomeOne;
    delete[] genomeTwo;

    produced = 4;
    return gametes;
}

Cell** Cell::meiosis(int& produced) const
{
    return makeGametes(produced, sharedSeed);
}

Cell** Cell::meiosis(int& produced, uint64_t seed) const
{
    uint64_t state = seed;
    return makeGametes(produced, state);
}

// ---------------------------------------------------------------- fertilization

Cell* Cell::fertilize(const Cell& father, const Cell& mother)
{
    if (father.valid == false || mother.valid == false) {
        return new Cell();
    }
    if (father.ploidy != 1 || mother.ploidy != 1) {
        return new Cell();
    }
    if (strcmp(father.species, mother.species) != 0) {
        return new Cell();
    }
    if (father.chromosomes != mother.chromosomes) {
        return new Cell();
    }
    if (father.genesPerChromosome != mother.genesPerChromosome) {
        return new Cell();
    }

    int n = father.chromosomes;
    int g = father.genesPerChromosome;
    char* genome = new char[2 * n * g + 1];
    for (int p = 0; p < n; p++) {
        for (int j = 0; j < g; j++) {
            genome[(2 * p) * g + j] = father.chromosomeList[p]->gene(j).allele;
            genome[(2 * p + 1) * g + j] = mother.chromosomeList[p]->gene(j).allele;
        }
    }
    genome[2 * n * g] = '\0';

    Cell* zygote = new Cell(father.species, 2, 2 * n, g, DEFAULT_TELOMERE, genome);
    if (zygote->valid == true) {
        for (int p = 0; p < n; p++) {
            zygote->setTelomere(2 * p, father.chromosomeList[p]->getTelomere());
            zygote->setTelomere(2 * p + 1, mother.chromosomeList[p]->getTelomere());
        }
    }
    delete[] genome;
    return zygote;
}

// ---------------------------------------------------------------- print

void Cell::print() const
{
    printf("%s | Ploidy: %d | Chromosomes: %d | Genes/Chr: %d | Telomeres: ",
        species, ploidy, chromosomes, genesPerChromosome);
    if (valid == false) {
        printf("-");
    }
    else {
        for (int i = 0; i < chromosomes; i++) {
            if (i > 0) {
                printf(",");
            }
            printf("%d", chromosomeList[i]->getTelomere());
        }
    }
    printf(" | Dominant: %d/%d (%.2f) | Valid: ", dominantCount(), totalLoci(), dominantRatio());
    if (valid == true) {
        printf("YES");
    }
    else {
        printf("NO");
    }
    char* genomeText = genomeString();
    printf(" | Genome: %s\n", genomeText);
    delete[] genomeText;
}

// ---------------------------------------------------------------- statistics

void Cell::setSeed(uint64_t s)
{
    sharedSeed = s;
}

uint64_t Cell::getSeed()
{
    return sharedSeed;
}

void Cell::setCopyErrorRate(int bp)
{
    copyErrorRate = clampNumber(bp, 0, 10000);
}

int Cell::getCopyErrorRate()
{
    return copyErrorRate;
}

void Cell::setCrossoverPercent(int p)
{
    crossoverPercent = clampNumber(p, 0, 100);
}

int Cell::getCrossoverPercent()
{
    return crossoverPercent;
}

int Cell::getLiveCells()
{
    return liveCells;
}

int Cell::getTotalCreated()
{
    return totalCreated;
}

int Cell::getTotalMutations()
{
    return totalMutations;
}

int Cell::getTotalCrossovers()
{
    return totalCrossovers;
}

int Cell::getRefusedDivisions()
{
    return refusedDivisions;
}

void Cell::resetStatistics()
{
    totalCreated = 0;
    totalMutations = 0;
    totalCrossovers = 0;
    refusedDivisions = 0;
    sharedSeed = 0;
    copyErrorRate = 100;
    crossoverPercent = 50;
}