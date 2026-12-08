#include <iostream>
using namespace std;

int* findEquilibriumIndices(int* arr, int size, int& count);
int balanceValue(int* arr, int size);
int* createBalancedArray(int* arr, int size, int& newSize);

int main(){

    int size = 0;
    int count = 0;
    int balancedTotalSum = 0;
    int newSize = 0;
    int* balancedArray = nullptr;

    cout << "Enter size of the array: ";
    cin >> size;

    int* arr = new int[size];

    for(int i = 0; i < size; i++){
        cout << "Enter value "<< i+1 <<": ";
        cin >> *(arr + i);
    }

    int* equilibriumIndices = findEquilibriumIndices(arr, size, count);
    balancedTotalSum = balanceValue(arr, size);

    if(balancedTotalSum != -1){
        balancedArray = createBalancedArray(arr, size, newSize);
    }

    cout << "\n";
    cout << "Balanced Total Sum: " << balancedTotalSum << endl;

    delete[] arr;
    arr = nullptr;

    delete[] equilibriumIndices;
    equilibriumIndices = nullptr;

    delete[] balancedArray;
    balancedArray = nullptr;

    return 0;
}

int* findEquilibriumIndices(int* arr, int size, int& count){

    count = 0;
    int left = 0;
    int right = 0;

    //debug print only
    for(int i = 0; i < size; i++){
        cout << arr[i] << " ";
    }

    for(int i = 0; i < size; i++){
        for(int j = i+1; j < size; j++){
            right += *(arr + j);
        }
        for(int j = 0; j < i; j++){
            left += *(arr + j);
        }

        if(left == right){
            count++;
        }
        left = 0;
        right = 0;
    }

    int* equilibriumIndices = new int[count];

    int k = 0;
    for(int i = 0; i < size; i++){
        for(int j = i+1; j < size; j++){
            right += *(arr + j);
        }
        for(int j = 0; j < i; j++){
            left += *(arr + j);
        }

        if(left == right){
            *(equilibriumIndices + k) = i;
            k++;
        }
        left = 0;
        right = 0;
    }

    if(count == 0){
        return nullptr;
    }

    return equilibriumIndices;
}

int balanceValue(int* arr, int size){

    int first = 0, last = 0, count = 0;
    int left = 0;
    int right = 0;
    int indexFirst = -1;
    int indexLast = -1;

    for(int i = 0; i < size; i++){
        for(int j = i+1; j < size; j++){
            right += *(arr + j);
        }
        for(int j = 0; j < i; j++){
            left += *(arr + j);
        }

        if(left == right){

            if(indexFirst == -1){
                indexFirst = i;
                indexLast = i;
            }else if(indexFirst != -1){
                indexLast = i;
            }
            count++;
        }
        
        left = 0;
        right = 0;
    }

    if(count == 0){ 
        return -1;
    }

    for(int i = 0; i < indexFirst; i++){
        first += *(arr + i);
    }

    for(int i = size-1; i > indexLast; i--){
        last += *(arr + i);
    }

    return first + last;
}

int* createBalancedArray(int* arr, int size, int& newSize){

    int left = 0;
    int right = 0;
    int indexFirst = -1;
    int indexLast = -1;

    for(int i = 0; i < size; i++){
        for(int j = i+1; j < size; j++){
            right += *(arr + j);
        }
        for(int j = 0; j < i; j++){
            left += *(arr + j);
        }

        if(left == right){

            if(indexFirst == -1){
                indexFirst = i;
                indexLast = i;
            }else if(indexFirst != -1){
                indexLast = i;
            }
            
        }
        
        left = 0;
        right = 0;
    }

    newSize = indexFirst + (size -  indexLast - 1);

    int* balancedArray = new int[newSize];
    
    int k = 0;
    for(int i = 0; i < indexFirst; i++){
        *(balancedArray + k) = *(arr + i);
        k++;
    }

    for(int i = indexLast+1; i < size; i++){
        *(balancedArray + k) = *(arr + i);
        k++;
    }

    return balancedArray;
}