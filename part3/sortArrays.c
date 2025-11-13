#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>

/* Page table entry structure */
typedef struct{
	int frameIndex;
	bool pa;
	bool modified;
	bool referenced;
	int age;
}PTable;

void inputSettings();
void memoryManagement();
int findTheSmallestClassPage();
void giveTheSecondChance();
int findTheOldestPage();
int findTheOldestAndDirtyPage();
void increaseAges();
int getRemovingFrameIndex();


char* algorithms[] = {"NRU","FIFO","SC","LRU", "WSClock"};

int frameSize = 0;
int numPhysical = 0;
int numVirtual = 0;
char* filename;
char* algorithm;

/*	Physical memory array 	*/
int* physicalMemory;
int* virtualAddresses;
/*	Page table variable	*/
PTable* table;


int prQuick = 0;
int prBubble = 0;
int prerefindex = 0;
int fifoIndex = 0;

int memoryQueue[256];
int queueIndex = 0;

int 
main(){
	inputSettings();
	return 0;
}

void 
replacementIncrement(char* tName){
	if(strcmp(tName,"Bubble Sort")==0){
		prBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		prQuick++;
	}
}

int 
getVirtualIndex(int frameIndex){
	int i;
	for(i = 0; i < numVirtual; ++i){
		if(table[i].pa == true){
			if (table[i].frameIndex == frameIndex)
				break;
		}
	}
	return i;
}

int 
getRemovingFrameIndex(){
	if(strcmp(algorithm,"FIFO")==0){
		return fifoIndex;
	}
	else if(strcmp(algorithm,"NRU")==0){
		return findTheSmallestClassPage();
	}
	else if(strcmp(algorithm,"SC")==0){
		return findTheOldestPage();
	}
	else if(strcmp(algorithm,"LRU")==0){
		// Her zaman listedeki en son sayfa(en yaşlı) çıkarılmaya adaydır.
		return table[memoryQueue[numPhysical - 1]].frameIndex;
	}
	else{
		return findTheOldestAndDirtyPage();
	}
}

int 
physicalIsFull(){
	/* Başlangıçta henüz gerçek belleğimiz tam dolmamıştır.	İlk önce tam doldurulmalıdır.	*/
	int result = 0;
	int i,j,k;

	for(i = 0; i < numPhysical; ++i){
		for(j = 0,k = 0; j < numVirtual; ++j){
			if(table[j].pa == true){
				if(table[j].frameIndex == i)
					k++;
			}
		}
		if(k==0)
			break;
	}
	if(i == numPhysical)
		result = -1;
	else
		result = i;

	return result;
}

void 
readPageFromFile(int page, char* tName){
	int value;
	int count = 0;
	int pagecount = 0;
	int real = 0;
	int virtualindex;
	// kaldıralacak virtual page'in index frame'i
	int pageindex;
	if((pageindex = physicalIsFull()) == -1){
		pageindex = getRemovingFrameIndex();
		virtualindex = getVirtualIndex(pageindex);
		if(table[virtualindex].modified == true){
			// Memoride artık virtual page yok ve güncellendiği için modified false edilir.
			table[virtualindex].referenced = false;
			table[virtualindex].modified = false;
			table[virtualindex].pa = false;
			table[virtualindex].age = 0;
		}
		// eğer kaldırılacak virtual page değiştirilmemişse
		else{			
			table[virtualindex].referenced = false;
			table[virtualindex].modified = false;
			table[virtualindex].pa = false;
			table[virtualindex].age = 0;
		}
		replacementIncrement(tName);
	}
	else{
		// memoride artık tüm sayfalar yüklü....
		if(strcmp(algorithm,"SC") == 0 || strcmp(algorithm,"LRU") == 0)
			memoryQueue[queueIndex++] = page;
	}
	// En eski page'in indexi güncellenir.
	if(strcmp(algorithm,"FIFO") == 0)
	    fifoIndex = (fifoIndex + 1) % numPhysical;
	table[page].frameIndex = pageindex;
	table[page].age = 0;
}

void 
increaseAges(){
	int i;
	for(i = 0; i < numVirtual; ++i){
		if(table[i].pa == true)
			table[i].age++;
	}
}

void 
pageTableOperation(int index, char* tName){
	int virtualpage = (index / frameSize);
	int offset = index % frameSize;
	// Page fault olsun yada olmasın tüm bellekte sayfaların yaşları artar.
	increaseAges();
	if(table[virtualpage].pa == false){
		readPageFromFile(virtualpage, tName);
		table[virtualpage].pa = true;
	}
	else
		giveTheSecondChance();
}

void 
set(unsigned int index, int value, char * tName){
	int virtualpage = (index / frameSize);
	int offset = index % frameSize;

	// önceki referansın'ın kaldırılması lazım artık yeni sayfaya referans veriyoruz..
	table[prerefindex].referenced = false;
	table[virtualpage].referenced = true;
	pageTableOperation(index, tName);
	// Fiziksel memori erişimi...
	// physicalMemory[table[virtualpage].frameIndex  * frameSize + offset] = value;
	// Modified olmalıdır.
	table[virtualpage].modified = true;
	// Eski referanslanmış sayfamız artık bu.
	prerefindex = virtualpage;
	virtualAddresses[index] = value;
}

int 
get(unsigned int index, char * tName){
	int virtualpage = (index / frameSize);
	int offset = index % frameSize;

	table[prerefindex].referenced = false;
	table[virtualpage].referenced = true;

	pageTableOperation(index, tName);

	prerefindex = virtualpage;

	return 	virtualAddresses[index];
}


void 
fillTheRandomsToVirtualAddress(){
	int i;
	int number;
	srand (1000);
	for(i = 0 ; i < numVirtual * frameSize; ++i){
		number = rand() % 10000;
		virtualAddresses[i] = number;
	}
}

void 
createPhysicalMemory(){
	physicalMemory = malloc(numPhysical * frameSize * sizeof(int));
	// memoryQueue = malloc(numPhysical *  sizeof(int));
}

void 
createVirtualAddresses(){
 	virtualAddresses = malloc(numVirtual * frameSize * sizeof(int));
}

void 
createPageTable(){
	table = (PTable*) malloc (numVirtual * sizeof(PTable));
}


/*--------------- SORTING ALGORITHMS --------------*/

void 
bubbleSortAlgorithm(int x){
   int i, j;
   int temp;
	for (i = 0; i < x-1; i++){  
		for (j = 0; j < x-i-1; j++){
			if (get(j, "Bubble Sort") > get(j + 1, "Bubble Sort")){
				temp = get(j, "Bubble Sort");
				set(j, get(j+1,"Bubble Sort"),"Bubble Sort");
				set(j + 1,temp,"Bubble Sort");
       		}
		}
	}
}

int 
partitionPart(int l, int h){
	int temp;
    int i = l - 1;
    int divisionPart;
 
    int p = get(h,"Quick Sort");
    for (int j = l; j <= h - 1; j++){
        if (get(j,"Quick Sort") < p){
            i++;
			temp = get(i,"Quick Sort");
			set(i,get(j,"Quick Sort"),"Quick Sort");
			set(j,temp,"Quick Sort");
        }
    }
    
    divisionPart = i + 1;
    temp = get(i+1,"Quick Sort");
    set(i+1,get(h,"Quick Sort"),"Quick Sort");
    set(h,temp,"Quick Sort");

    return divisionPart;
}

void 
quickSortAlgorithm(int l, int h){
	int p;
    if (l < h){
        p = partitionPart(l, h);
        quickSortAlgorithm(l,p-1);
        quickSortAlgorithm(p+1,h);
    }
}


/*----------- SORTING THREADS OPERATIONS ----------*/

void* 
bubbleSortThread(void *ptr){
	int size = frameSize * numVirtual;
    bubbleSortAlgorithm((size/2));
    pthread_exit(NULL);
}

void* 
quickSortThread(void *ptr){
	int size = frameSize * numVirtual;
	quickSortAlgorithm(size/2 , size - 1);
    pthread_exit(NULL);
}

void 
addressSortOperation(){
	pthread_t bubbleSort;
	pthread_t quickSort;


	pthread_create(&bubbleSort, NULL, bubbleSortThread, NULL);
	pthread_join(bubbleSort, NULL);
	printf("Bubble sort 	page replacement = %d.\n",prBubble);

	pthread_create(&quickSort, NULL, quickSortThread, NULL);
	pthread_join(quickSort, NULL);
	printf("Quick sort 	page replacement = %d.\n",prQuick);

}

void 
memoryManagement(){
	int i;
	/*	To create physical memory 	*/
	createPhysicalMemory();

	/*	To create virtual address space	*/
	createVirtualAddresses();

	/*	To create page table strucuture	*/
	createPageTable();

	// remove(filename);
	/*	To fill the virtual addresses with random numbers	*/
	fillTheRandomsToVirtualAddress();

	addressSortOperation();
/*
	printf("Physical Memory \n");
	for(i=0; i < numPhysical * frameSize; ++i)
		printf("%d ",physicalMemory[i]);
	printf("\n");
*/
//	free(memoryQueue);
	free(table);
	free(physicalMemory);
}

/*---------- PROGRAM ARGUMENTS INPUT TESTING ---------*/

void 
inputSettings(char* argv[]){
	// 2
	frameSize = 4;
	// 129
	int bound = 129;
	int minbubble = 0;
	int minb = 4;
	int minquick = 0;
	int minq = 4;
	int i;
	char bestBubble[20]= "";
	char bestQuick [20]= "";
	// heapde yer yeterli değil.
	while(frameSize < bound){
		// 128
		numPhysical = 128 / frameSize;
		// 1024
		numVirtual = 1024 / frameSize;

		for(i=0; i<5; ++i){
			algorithm = algorithms[i];
			filename = "test.dat";
			printf("Algorithm: %s\n",algorithm);
			printf("--------------------------------------------\n");
			printf("Frame size = %d.\n",frameSize);
			printf("Physical pages number = %d.\n",numPhysical);
			printf("Virtual pages number = %d.\n",numVirtual);

			prQuick = 0;
			prBubble = 0;
			prerefindex = 0;
			fifoIndex = 0;
			queueIndex = 0;

			memoryManagement();

			if(frameSize==4){
				minbubble = prBubble; 
				minquick = prQuick;
			}
			else{
				if(prBubble < minbubble){
					minbubble = prBubble;
					minb = frameSize;
					strcpy(bestBubble,algorithm);
				}
				if(prQuick < minquick){
					minquick = prQuick;
					minq = frameSize;
					strcpy(bestQuick,algorithm);
				}
			}
			printf("____________________________________________\n");
		}
		frameSize *= 2;
	}
	printf("Bubble sort için en iyi frame size = %d.\n",minb);
	printf("Quick sort için en iyi frame size = %d.\n",minq);
	printf("-------------------------------------------------\n");	
	printf("Bubble sort için en iyi algoritma => %s\n",bestBubble);
	printf("Quick sort için en iyi algoritma => %s\n",bestQuick);
}



int 
findTheOldestAndDirtyPage(){
	int i;
	int oldestAge = 0;
	int result = -1;
	for(i = 0; i < numVirtual; ++i){
		if(table[i].pa == true && table[i].referenced == false){
			if(table[i].modified == false){
				if(table[i].age > oldestAge){
					oldestAge = table[i].age;
					result = table[i].frameIndex;
				}
			}
			else{
				if(result == -1){
					if(table[i].age > oldestAge){
						oldestAge = table[i].age;
						result = table[i].frameIndex;
					}
				}
			}
		}
	}
	return result;
}

int 
findTheOldestPage(){
	int i;
	int result;
	for(;;){
		if(table[memoryQueue[0]].referenced == false){
			result = table[memoryQueue[0]].frameIndex;
			break;
		}
		else{
			// referansını false yapmak lazım...
			table[memoryQueue[0]].referenced = false;
			// o sayfayı listenin en sonun eklemek lazım...
			giveTheSecondChance();
		}
	}
	return result;
}


void 
giveTheSecondChance(){
	int temp;
	int i;
	for(i = 0; i < numPhysical; ++i){
		temp = memoryQueue[i];
		memoryQueue[i] = memoryQueue[i + 1];
		memoryQueue[i + 1] = temp;
	}
}

int 
findTheSmallestClassPage(){
	int i;
	int class_1 = -1, class_2 = -1, class_3 = -1, class_4 = -1;
	for(i = 0; i < numVirtual; ++i){
		if(table[i].pa == true){
			if(table[i].referenced == 0 && table[i].modified ==0){
				class_1 = i;
				break;
			}
			else if(table[i].referenced == 0 && table[i].modified == 1){
				class_2 = i;
			}
			else if(table[i].referenced == 1 && table[i].modified == 0){
				class_3 = i;
			}
			else{
				class_4 = i;
			}
		}
	}
	// virtual page'in fiziksel bellekte eşleştiği sayfasının başlangıc addresi
	if(class_1 != -1)
		return table[class_1].frameIndex;
	if(class_2 != -1)
		return table[class_2].frameIndex;
	if(class_3 != -1)
		return table[class_3].frameIndex;
	return table[class_4].frameIndex;
}