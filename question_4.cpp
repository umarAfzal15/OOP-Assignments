#include <iostream>
#include <cstdlib>
#include <ctime>
using namespace std;


char*** createGrid(int z);
void allocateLayers(char*** grid, int z, int y, int x, int &Boundary);
void allocateRows(char*** grid, int y, int x, int &index);
void initializeGrid(char*** grid, int z, int y, int x, int zBoundary, int yBoundary, int xBoundary); 
bool checkBounds(int z, int y, int x, int size);//
bool searchDirection(char*** grid, const char* word, int z, int y, int x, int dz, int dy, int dx, int index, int size);//
void searchCells(char*** grid, const char* word, int z, int y, int x, int size);//
bool searchDirections(char*** grid, const char* word, int z, int y, int x, int size);//
void displayColumns(char*** grid, int z, int y, int x, int zBoundary, int yBoundary, int xBoundary);
void displayRows(char*** grid, int z, int y, int x, int zBoundary, int yBoundary);
void displayLayers(char*** grid, int z, int y, int x, int zBoundary);
void deleteRows(char*** grid, int z, int y, int yBoundary);
void deleteGrid(char*** grid, int z, int y, int zBoundary);


int main(){

    int z, y, x;
    char*** grid;
    int Boundary = 0;
    int xBoundary = 0, yBoundary = 0, zBoundary = 0;
    int size;

    srand(time(0));

    cout << "Enter the value of Z(layer): ";
    cin >> z;

    cout << "Enter size of Y: ";
    cin >> y;

    cout << "Enter size of X: ";
    cin >> x;

    grid = createGrid(z);

    allocateLayers(grid, z, y, x, Boundary);
    initializeGrid( grid, z, y, x, zBoundary, yBoundary, xBoundary);

    displayLayers(grid, z, y, x, zBoundary);

    size = z;

    searchCells(grid, "CODE", 0, 0, 0, size);
    searchCells(grid, "CPLUS", 0, 0, 0, size);
    searchCells(grid, "ARRAY", 0, 0, 0, size);
    searchCells(grid, "SEARCH", 0, 0, 0, size);

    deleteGrid(grid, z, y, zBoundary);

    delete[] grid;
    grid = nullptr;

    return 0;
}

char*** createGrid(int z){

    char*** grid = new char**[z];

    return grid;
}

void allocateLayers(char*** grid, int z, int y, int x, int &Boundary){

    int index = 0;

    *(grid) = new char*[y];

    Boundary++;

    allocateRows(grid, y, x, index);
    if(Boundary < z){
        allocateLayers((grid+1), z, y, x, Boundary);
    }

    return;
}

void allocateRows(char*** grid, int y, int x, int &index){
    
    *(*(grid)+index) = new char[x];
    index++;

    if(index < y){
        allocateRows(grid, y, x, index);
    }

    return;
}

void initializeGrid(char*** grid, int z, int y, int x, int zBoundary, int yBoundary, int xBoundary){

    int randomLetter = 'A' + (rand() % 26);

    if(z == zBoundary){
        return;
    }

    if(xBoundary < x && y != yBoundary){

        *(*(*(grid + zBoundary) + yBoundary) + xBoundary) = randomLetter;
        xBoundary++;
        initializeGrid( grid, z, y, x, zBoundary, yBoundary, xBoundary);

    }else if(yBoundary < y && zBoundary != z){

        xBoundary = 0;
        yBoundary++;
        initializeGrid( grid, z, y, x, zBoundary, yBoundary, xBoundary);

    }else {
        xBoundary = 0;
        yBoundary = 0;
        zBoundary++;
        initializeGrid( grid, z, y, x, zBoundary, yBoundary, xBoundary);
    }

} 

bool checkBounds(int z, int y, int x, int size){
    if(z < 0 || z >= size || y < 0 || y >= size || x < 0 || x >= size){
        return false;
    }
    return true;
}

bool searchDirection(char*** grid, const char* word, int z, int y, int x, int dz, int dy, int dx, int index, int size){
    if(*(word + index) == '\0'){
        return true;
    }

    if(checkBounds(z, y, x, size) == false){
        return false;
    }

    if(*(*(*(grid + z) + y) + x) != word[index]){
        return false;
    }

    return searchDirection(grid, word, z + dz, y + dy, x + dx, dz, dy, dx, index + 1, size);
}

bool searchDirections(char*** grid, const char* word, int z, int y, int x, int size){
    bool found = false;

    if(searchDirection(grid, word, z, y, x, 0, 0, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: X axis Movement: (0, 0, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 0, 0, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: X axis (Reverse) Movement: (0, 0, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 0, 1, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: Y axis Movement: (0, 1, 0)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 0, -1, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: Y axis (Reverse) Movement: (0, -1, 0)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 1, 0, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: Z axis Movement: (1, 0, 0)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, -1, 0, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: Z axis (Reverse) Movement: (-1, 0, 0)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 0, 1, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XY diagonal Movement: (0, 1, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 0, -1, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XY diagonal (Reverse) Movement: (0, -1, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 0, -1, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XY diagonal Movement: (0, -1, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 0, 1, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XY diagonal (Reverse) Movement: (0, 1, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 1, 0, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XZ diagonal Movement: (1, 0, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, -1, 0, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XZ diagonal (Reverse) Movement: (-1, 0, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, -1, 0, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XZ diagonal Movement: (-1, 0, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 1, 0, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XZ diagonal (Reverse) Movement: (1, 0, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 1, 1, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: YZ diagonal Movement: (1, 1, 0)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, -1, -1, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: YZ diagonal (Reverse) Movement: (-1, -1, 0)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, -1, 1, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: YZ diagonal Movement: (-1, 1, 0)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 1, -1, 0, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: YZ diagonal (Reverse) Movement: (1, -1, 0)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 1, 1, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal Movement: (1, 1, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, -1, -1, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal (Reverse) Movement: (-1, -1, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, -1, 1, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal Movement: (-1, 1, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 1, -1, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal (Reverse) Movement: (1, -1, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, 1, -1, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal Movement: (1, -1, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, -1, 1, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal (Reverse) Movement: (-1, 1, -1)\n";
        found = true;
    }

    if(searchDirection(grid, word, z, y, x, -1, -1, 1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal Movement: (-1, -1, 1)\n";
        found = true;
    }
    if(searchDirection(grid, word, z, y, x, 1, 1, -1, 0, size)){
        cout << "Found \"" << word << "\" at (" << z << ", " << y << ", " << x << ") Direction: XYZ diagonal (Reverse) Movement: (1, 1, -1)\n";
        found = true;
    }

    return found;
}

void searchCells(char*** grid, const char* word, int z, int y, int x, int size){
    if(z == size){
        return;
    }

    searchDirections(grid, word, z, y, x, size);

    if(x + 1 < size){
        searchCells(grid, word, z, y, x + 1, size);
    }
    else if(y + 1 < size){
        searchCells(grid, word, z, y + 1, 0, size);
    }
    else{
        searchCells(grid, word, z + 1, 0, 0, size);
    }
}

void displayColumns(char*** grid, int z, int y, int x, int zBoundary, int yBoundary, int xBoundary){

    if(xBoundary == x){
        cout << endl;
        return;
    }

    cout << *(*(*(grid + zBoundary) + yBoundary) + xBoundary) << " ";

    displayColumns(grid, z, y, x, zBoundary, yBoundary, xBoundary+1);

    return;
}

void displayRows(char*** grid, int z, int y, int x, int zBoundary, int yBoundary){

    if(yBoundary == y){
        return;
    }

    int xBoundary = 0;

    displayColumns(grid, z, y, x, zBoundary, yBoundary, xBoundary);

    displayRows(grid, z, y, x, zBoundary, yBoundary+1);

    return;
}

void displayLayers(char*** grid, int z, int y, int x, int zBoundary){

    if(zBoundary == z){
        return;
    }

    int yBoundary = 0;


    cout << "Layer: " << zBoundary << endl;
    displayRows(grid, z, y, x, zBoundary, yBoundary);
    
    displayLayers(grid, z, y, x, zBoundary+1);

    return;
}

void deleteRows(char*** grid, int z, int y,int zBoundary, int yBoundary){

    if(yBoundary == y){
        return;
    }

    delete[] *(*(grid + zBoundary) + yBoundary);
    *(*(grid + zBoundary) + yBoundary) = nullptr;

    deleteRows(grid, z, y, zBoundary, (yBoundary+1));

}

void deleteGrid(char*** grid, int z, int y, int zBoundary){

    if(zBoundary == z){
        return;
    }

    int yBoundary = 0;
    deleteRows(grid, z, y, zBoundary, yBoundary);

    delete[] *(grid + zBoundary);
    *(grid + zBoundary) = nullptr;

    deleteGrid(grid, z, y, zBoundary + 1);

}