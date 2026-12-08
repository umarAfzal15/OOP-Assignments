#include <iostream>
using namespace std;

int** createGrid(int** grid, int rows, int cols);
void inputGrid(int** grid, int rows, int cols);
void displayGrid(int** grid, int rows, int cols);
int countCells(int** grid, int rows, int cols, int value);
void findFirstCell(int** grid, int rows, int cols, int value, int& row, int&col);
bool isValidMove(int** grid, int** visited, int rows, int cols, int r, int c);//
int countReachable(int** grid, int** visited, int rows, int cols, int r, int c);//
int countAccessibleVictims(int** grid, int** visited, int rows, int cols);//
int countIsolatedVictims(int** grid, int** visited, int rows, int cols);//
void analyzeSupplyPoints(int** grid, int** visited, int rows, int cols);//
int** createVictimReport(int** grid, int** visited, int rows, int cols, int& count);//
int** createEvacuationGrid(int** grid, int** visited, int rows, int cols);//
int largestConnectedRegion(int** grid, int rows, int cols);//
void deleteGrid(int** grid, int rows);//

int main(){

    int rows, cols;
    int row = -1, col = -1; //coordinates.
    int reachableCells = 0;
    int accessibleVictims = 0;
    int isolated = 0;
    int count = 0;

    int** grid = nullptr;

    cout << "Enter number of rows: ";
    cin >> rows;

    cout << "Enter number of columns: ";
    cin >> cols;
    
    int** visited = new int*[rows];

    for(int i = 0; i < rows; i++){
        *(visited + i) = new int[cols];
    }

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            *(*(visited + i) + j) = 0;
        }
    }

    grid = createGrid(grid, rows, cols); //returns double pointer.
    inputGrid(grid, rows, cols);
    displayGrid(grid, rows, cols);
    cout << "Grid Size: (" << rows <<" X "<< cols <<")" << endl;

    int empty = countCells(grid, rows, cols, 0);
    int blocked = countCells(grid, rows, cols, 1);
    int victims = countCells(grid, rows, cols, 2);
    int supplies = countCells(grid, rows, cols, 3);
    int teams = countCells(grid, rows, cols, 4);

    cout << "Total Cells: " << rows*cols << endl;
    cout << "Empty Areas: " << empty << endl;
    cout << "Blocked Areas: " << blocked << endl;
    cout << "Victims: " << victims << endl;
    cout << "Supply Points: " << supplies << endl;
    cout << "Emergency Teams: " << teams << endl;

    findFirstCell( grid, rows, cols, 4, row, col);

    int r = row, c = col;
    if(row != -1){
        reachableCells = 1 + countReachable(grid, visited, rows, cols, r, c);
    }

    cout << "Reachable Cells: " << reachableCells << endl;
    accessibleVictims = countAccessibleVictims(grid, visited, rows, cols);
    cout << "Accessibl Victims: " << accessibleVictims << endl;

    isolated = countIsolatedVictims(grid, visited, rows, cols);
    cout << "Isolated victims are: " << isolated << endl;

    analyzeSupplyPoints(grid, visited, rows, cols);

    int** victimReport = createVictimReport(grid, visited, rows, cols, count);

    int** evacuationGrid = createEvacuationGrid(grid, visited, rows, cols);

    int largest_connected_region = largestConnectedRegion(grid, rows, cols);
    cout << "Largest Connected Region: " << largest_connected_region << endl;

    cout << "Visited Grid" << endl;
    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){

            //*(*(visited + i) + j) = 0;
            cout << " " << *(*(visited + i) + j);
        }
        cout << "\n";
    }

    cout << "Evacuation Grid" << endl;
    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){

            //*(*(visited + i) + j) = 0;
            cout << " " << *(*(evacuationGrid + i) + j);
        }
        cout << "\n";
    }

    cout << "Victims Report" << endl;
    for(int i = 0; i < count; i++){
        cout << "Position of Victim"<< i+1 << "is: (";
        for(int j = 0; j < 2; j++){

            if(j == 0){
                cout << victimReport[i][j] << ",";
            }

            if(j == 1){
                cout << victimReport[i][j] << ")" << endl; 
            }
        }
    }


    for(int i = 0; i < rows; i++){
        delete[] *(visited + i);
        *(visited + i) = nullptr;
    }

    delete[] visited;
    visited = nullptr;

    for(int i = 0; i < rows; i++){
        delete[] *(victimReport + i);
        *(victimReport + i) = nullptr;
    }

    delete[] victimReport;
    victimReport = nullptr;

    for(int i = 0; i < rows; i++){
        delete[] *(evacuationGrid + i);
        *(evacuationGrid + i) = nullptr;
    }

    delete[] evacuationGrid;
    evacuationGrid = nullptr;

    delete[] grid;
    grid = nullptr;

    return 0;
}

int** createGrid(int** grid, int rows, int cols){
    grid = new int*[rows];

    for(int i = 0; i < rows; i++){
        *(grid + i) = new int[cols];
    }

    return grid;
}

void inputGrid(int** grid, int rows, int cols){

    cout << "Enter number(0, 1, 2, 3, 4): "<< endl;
    cout << "0 = Empty / Safe Area "<< endl;
    cout << "1 = Blocked Area "<< endl;
    cout << "2 = Victi: "<< endl;
    cout << "3 = Emergency Supply Point: "<< endl;
    cout << "4 = Emergency Response Team: "<< endl;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            cout << "Enter the codition of cell ["<< i+1 << "][" << j+1 << "]: ";
            cin >> *(*(grid + i) + j);
            while(*(*(grid + i) + j) > 4){
                cout << "Only 0, 1, 2, 3, 4 numbers are allowed\n\n";
                cout << "Enter the codition of cell ["<< i+1 << "][" << j+1 << "]: ";
                cin >> *(*(grid + i) + j);
            }
        }
    }

    return;
}

void displayGrid(int** grid, int rows, int cols){

    cout << "The Grid" << endl;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            cout << " " << *(*(grid + i) + j);
        }
        cout << "\n";
    }

    return;
}

int countCells(int** grid, int rows, int cols, int value){

    int count = 0;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            if(*(*(grid + i) + j) == value){
                count++;
            }
        }
    }

    return count;
}

void findFirstCell(int** grid, int rows, int cols, int value, int& row, int&col){

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            if(*(*(grid + i) + j) == value){
                row = i;
                col = j;
                return;
            }
        }
    }

    return;
}

bool isValidMove(int** grid, int** visited, int rows, int cols, int r, int c){

    if(r >= rows || r < 0 || c >= cols || c < 0){
        return false;
    }else if(*(*(grid + r) + c) == 1){
        return false;
    }else if(*(*(visited + r) + c) == 1){
        return false;
    }
    

    return true;
}

int countReachable(int** grid, int** visited, int rows, int cols, int r, int c){

    visited[r][c] = 1;
    int reachableCells = 0;

    if(isValidMove(grid, visited, rows, cols, r + 1, c) == true){
      reachableCells +=  1 + countReachable(grid, visited, rows, cols, r + 1, c);
    }
    if(isValidMove(grid, visited, rows, cols, r, c + 1) == true){
      reachableCells +=  1 + countReachable(grid, visited, rows, cols, r, c + 1);
    }
    if(isValidMove(grid, visited, rows, cols, r - 1, c) == true){
       reachableCells += 1 + countReachable(grid, visited, rows, cols, r - 1, c);
    }
    if(isValidMove(grid, visited, rows, cols, r, c - 1) == true){
       reachableCells += 1 + countReachable(grid, visited, rows, cols, r, c - 1);
    }

    return reachableCells;
}

int countAccessibleVictims(int** grid, int** visited, int rows, int cols){

    int totalVictims = 0, accessibleVictims = 0, inaccessibleVictims = 0;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            if( (*(*(grid + i) + j) == 2) && (*(*(visited + i) + j) == 1) ){
                totalVictims++;
                accessibleVictims++;
            }else if((*(*(grid + i) + j) == 2) && (*(*(visited + i) + j) != 1)) {
                totalVictims++;
                inaccessibleVictims++;
            }
        }
    }

    cout << "Total Victims: " << totalVictims << endl;
    cout << "Inaccessible Victims: " << inaccessibleVictims << endl;

    return accessibleVictims;
}

int countIsolatedVictims(int** grid, int** visited, int rows, int cols){

    int isolated = 0;

    for(int i = 1; i < rows-1; i++){
        for(int j = 1; j < cols-1; j++){
            if((*(*(grid + i) + j) == 2) && (*(*(visited + i) + j) == 0)){
                if(i + 1 >= rows || i - 1 < 0 || j + 1 >= cols || j - 1 < 0){
                    if( (visited[i+1][j] == 0) || (visited[i-1][j] == 0) || (visited[i][j+1] == 0) || (visited[i][j-1] == 0) ){
                        isolated++;
                    }
                }
            }
        }
    }

    return isolated;
}

void analyzeSupplyPoints(int** grid, int** visited, int rows, int cols){
    
    int total = 0;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            if((*(*(grid + i) + j) == 3) && (*(*(visited + i) + j) == 1)){
                total++;
                cout << "Supply Point Position: [" << i <<"][" << j << "]" << endl;
                cout<< "Reachability: YES" << endl;
            }else if((*(*(grid + i) + j) == 3) && (*(*(visited + i) + j) == 0)){
                total++;
                cout << "Supply Point Position: [" << i <<"][" << j << "]" << endl;
                cout<< "Reachability: NO" << endl;
            }
        }
    }

    if(total == 0){
        cout << "No supply point exists." << endl;
    }
    return;
}

int** createVictimReport(int** grid, int** visited, int rows, int cols, int& count){

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            if( (*(*(grid + i) + j) == 2) && (*(*(visited + i) + j) == 1) ){
                count++;
            }
        }
    }

    int** victimReport = new int*[count];

    for(int i = 0; i < count; i++){
        *(victimReport + i) = new int[2];
    }

    int k = 0, l = 0;
    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            if( (*(*(grid + i) + j) == 2) && (*(*(visited + i) + j) == 1) ){
                victimReport[k][l] = i;
                l++;
                victimReport[k][l] = j;
                k++;
                l = 0;
            }
        }
    }

    return victimReport;
}

int** createEvacuationGrid(int** grid, int** visited, int rows, int cols){
    int** evacuationGrid = new int*[rows];

    for(int i = 0; i < rows; i++){
        evacuationGrid[i] = new int[cols];
    }

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){

            if( (*(*(grid + i) + j) == 0) && (*(*(visited + i) + j) == 1) ){
                evacuationGrid[i][j] = 5;
            }else if( (*(*(grid + i) + j) == 2) && (*(*(visited + i) + j) == 1) ){
                evacuationGrid[i][j] = 6;
            }else {
                evacuationGrid[i][j] = grid[i][j];
            }

        }
    }

    return evacuationGrid;
}

int largestConnectedRegion(int** grid, int rows, int cols){

    int** visited = new int*[rows];

    for(int i = 0; i < rows; i++){
        *(visited + i) = new int[cols];
    }

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            *(*(visited + i) + j) = 0;
        }
    }

    int maxRegion = 0;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){

            if(*(*(grid + i) + j) != 1 && *(*(visited + i) + j) == 0){

                int currentSize = 1 + countReachable(grid, visited, rows, cols, i, j);

                if(currentSize > maxRegion){
                    maxRegion = currentSize;
                }
            }
        }
    }

    for(int i = 0; i < rows; i++){
        delete[] *(visited + i);
        *(visited + i) = nullptr;
    }

    delete[] visited;
    visited = nullptr;

    return maxRegion;
}

void deleteGrid(int** grid, int rows){

    for(int i = 0; i < rows; i++){
        delete[] grid[i];
        grid[i] = nullptr;
    }

}