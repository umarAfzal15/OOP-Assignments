#include <iostream>
#include <math.h>
using namespace std;

int** createMatrix(int rows, int cols);
void inputMatrix(int** matrix, int rows, int cols);
int diagonalDifference(int** matrix, int n);
int dominantRow(int** matrix, int n);
int** rotateMatrix(int** matrix, int n);
int matrixBalance(int** matrix, int n);
bool isBalancedMatrix(int** matrix, int n);
int** transformMatrix(int** matrix, int n);
void displayMatrix(int** matrix, int** rotatedMatrix, int** transformedMatrix, int n);
void deleteMatrix(int** matrix, int** rotatedMatrix, int** transformedMatrix, int n);

int main(){

    int rows, cols;
    int** matrix = nullptr;
    int** rotatedMatrix = nullptr;
    int** transformedMatrix = nullptr;
    int diagonal_diff;
    int dominant_row = 0;
    int balancedValue = 0;
    int is_balanced_matrix;
    
    cout << "Enter rows of Matrix: ";
    cin >> rows;

    while(rows != cols){
        cout << "Enter columns of Matrix: ";
        cin >> cols;

        if(rows != cols){
            cout << "Rows and Columns must be same:" << endl;
        }
    }

    int n = rows;

    matrix = createMatrix(rows, cols);
    inputMatrix(matrix, rows, cols);
    diagonal_diff = diagonalDifference(matrix, n);
    dominant_row = dominantRow(matrix, n);
    rotatedMatrix = rotateMatrix(matrix, n);
    balancedValue = matrixBalance(matrix, n);
    is_balanced_matrix = isBalancedMatrix(matrix, n);
    transformedMatrix = transformMatrix(matrix, n);
    displayMatrix(matrix, rotatedMatrix, transformedMatrix, n);

    cout << "\nDiagonal Difference is: " << diagonal_diff << endl;
    cout << "Dominant Row is: " << dominant_row << endl;

    cout << "Balanced value is: " << balancedValue << endl;

    if(is_balanced_matrix){
        cout << "The Matrix is balanced" << "\n" << endl;
    }else {
        cout << "The Matrix is not balanced"<< "\n" << endl;
    }

    matrix = nullptr;
    rotatedMatrix = nullptr;
    transformedMatrix = nullptr;

    return 0;
}

int** createMatrix(int rows, int cols){

    int** createMatrix = new int*[rows];

    for(int i = 0; i < rows; i++){
        *(createMatrix + i) = new int[cols];
    }

    return createMatrix;
}

void inputMatrix(int** matrix, int rows, int cols){
    
    cout << "Enter values in the Matrix: " << endl;

    for(int i = 0; i < rows; i++){
        for(int j = 0; j < cols; j++){
            cout << "Enter value of: ["<<i<<"][" <<j<< "]: ";
            cin >> *(*(matrix+i)+j);
        }
    }

    return;
}

int diagonalDifference(int** matrix, int n){

    int primary = 0;
    int secondary = 0;
    
    for (int i = 0; i < n; i++){
        primary += *(*(matrix + i) + i);
        secondary += *(*(matrix + i) + (n - 1 - i));
    }

    return (primary-secondary);
}

int dominantRow(int** matrix, int n){

    int row = 0;
    int previous;
    int previousSum = 0;
    int dominantRow = 0;
    int dominantIndex = -1;

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            row += *(*(matrix+i)+j);
        }

        if(row >= dominantRow){

            int rTemp = dominantRow;
            dominantRow = row;
            previousSum = rTemp;
            
            int iTemp = dominantIndex;
            dominantIndex = i;
            previous = iTemp;

        }
        row = 0;
    }

    if(previousSum == dominantRow){
        return previous;
    }else {
        return dominantIndex;
    }
}

int** rotateMatrix(int** matrix, int n){

    int** createtransformedMatrix = new int*[n];

    for(int i = 0; i < n; i++){
        *(createtransformedMatrix + i) = new int[n];
    }

    int k = 0, l= 0;
    for(int j = 0; j < n; j++){
        for(int i = n-1; i >= 0; i--){
            *(*(createtransformedMatrix + k) + l) = *(*(matrix + i) + j);
            l++;
        }
        k++;
        l = 0;
    }

    return createtransformedMatrix;
}

int matrixBalance(int** matrix, int n){

    int upperVal = 0;
    int lowerVal = 0;

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            if(j > i){
                upperVal += *(*(matrix+i)+j);
            }
            
            if(i > j){
                lowerVal += *(*(matrix+i)+j);
            }
        }
    }

    return upperVal - lowerVal;
}

bool isBalancedMatrix(int** matrix, int n){

    int diagonal_diff;
    int balancedValue = -1;

    int rowSum = 0;
    int numOfDominantRows = 1;
    int previousSum = 0;
    int dominantRow = 0;
    
    diagonal_diff = diagonalDifference(matrix, n);

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            rowSum += *(*(matrix+i)+j);
        }

        if(rowSum >= dominantRow){

            int rTemp = dominantRow;
            dominantRow = rowSum;
            previousSum = rTemp;

        }
        rowSum = 0;
    }

    if(previousSum == dominantRow){
        numOfDominantRows = -1;
    }

    balancedValue = matrixBalance(matrix, n);

    if(diagonal_diff == 0 && numOfDominantRows == 1 && balancedValue == 0){
        return true;
    }else {
        return false;
    }

}

int** transformMatrix(int** matrix, int n){ 

    int** transformedMatrix = new int*[n]; 

    for(int i = 0; i < n; i++){ 
        *(transformedMatrix + i) = new int[n]; 
    } 

    for(int i = 0; i < n; i++){ 
        for(int j = 0; j < n; j++){ 
            if(i == j){ 

                *(*(transformedMatrix + i) + j) = (*(*(matrix + i) + j)) * (*(*(matrix + i) + j));

            } else if(j == n - 1 - i){

                *(*(transformedMatrix + i) + j) = abs(*(*(matrix + i) + j));

            }else{

                *(*(transformedMatrix + i) + j) = *(*(matrix + i) + j);
                
            } 
        } 
    } 

    return transformedMatrix; 
}

void displayMatrix(int** matrix, int** rotatedMatrix, int** transformedMatrix, int n){

    cout << "\nOriginal Matrix" << endl;

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            cout << *(*(matrix + i) + j) << " ";
        }

        cout << endl;
    }

    cout << "\nRotated Matrix" << endl;

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            cout << *(*(rotatedMatrix + i) + j) << " ";
        }

        cout << endl;
    }

    cout << "\nTransformed Matrix" << endl;

    for(int i = 0; i < n; i++){
        for(int j = 0; j < n; j++){
            cout << *(*(transformedMatrix + i) + j) << " ";
        }

        cout << endl;
    }

    return;
}

void deleteMatrix(int** matrix, int** rotatedMatrix, int** transformedMatrix, int n){

    for(int i = 0; i < n; i++){
        delete[] matrix[i];
        delete[] rotatedMatrix[i];
        delete[] transformedMatrix[i];
    }

    delete[] matrix;
    delete[] rotatedMatrix;
    delete[] transformedMatrix;

}