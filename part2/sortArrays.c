/*
	T.Bayram KOMUT
	131044010
*/
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <math.h>
#include <pthread.h>
#include <stdbool.h>
#include <time.h>

/*--------------- STRUCTURE DEFINITIONS --------------*/

/* Page table entry structure */
typedef struct{
	int frameIndex;
	bool pa;
	bool modified;
	bool referenced;
}PTable;

/*--------------- FUNCTION SIGNATURES ---------------*/

/*	Input Value Checking Functions	*/
void inputSettings(char* argv[]);
void checkIntegerCast(char definition[],char variable[],int* number);
void algorithmTest(char algo[]);

/*	Memory Management Steps Functions	*/
void memoryManagement(char* tableType);
void createPhysicalMemory();
void createVirtualAddresses();
void createPageTable();
void fillTheRandomsToVirtualAddress();
void addressSortOperation();
void programRemovingFromMemory();

/*	Sorting Operations Functions	*/
void bubbleSortAlgorithm(int x);
void quickSortAlgorithm(int lowIndex, int highIndex);
int partitionPart(int lowIndex, int highIndex);

/*	Searching Operations Functions 	*/
int linearSearchAlgorithm(int number);
int binarySearchAlgorithm(int number, int leftIndex, int rightIndex);
void addressSearchOperation();

/*	To access to virtual memory addresses 	*/
void set(unsigned int index, int value, char * tName);
int get(unsigned int index, char * tName);
void pageTableOperation(int index, char* tName);
void readPageFromFile(int page, char* tName);
int physicalIsFull();
void loadPageToDisk(int x, int y);
void loadToDisk(int number, int index);
int getVirtualIndex(int frameIndex);

/*	NRU Algorithm Functions	*/
int getRemovingFrameIndex();
int findTheSmallestClassPage();

/* SC Algorithm Functions	*/
int findTheOldestPage();
void giveTheSecondChance();

/* WSClock Algorithm Functions 	*/
void increaseAges();
int findTheOldestAndDirtyPage();

void printPageTable();

void readIncrement(char* tName);
void writeIncrement(char* tName);
void replacementIncrement(char* tName);
void missIncrement(char* tName);
void wsIncrement(char* tName);
void diskReadIncrement(char* tName);
void diskWriteIncrement(char* tName);

/*---------------- GLOBAL VARIABLES -----------------*/

/*	5 Page replacement algoritması. 	*/
char* algorithms[] = {"NRU","FIFO","SC","LRU","WSCLOCK"};

/*	Physical memory array 	*/
int* physicalMemory;
int* virtualAddress;

/* En son kullanılan sayfalar listesini tutan array ve index */
int* memoryQueue;
int queueIndex = 0;

/* Önceki page faultta reference verilmiş ve şuan reference verilmeyen sayfayı tutan değişkendir.	*/
int prerefindex = 0;

/*	Virtual adress içeriklerini tutan ve WSClock algoritması için yaş bilgisini tutan dizi 	*/
int* firstHalf;
int* secondHalf;
int* ages;

/*	Page table variable	*/
PTable* table;

/*	Page and frame values	*/
int frameSize = 0;
int numPhysical = 0;
int numVirtual = 0;
int pageTablePrintInt = 0;
char* filename;
char* algorithm;

/* FIFO algoritmasına göre en eski virtual page'ın bulunduğu frame index'i tutuyor. Başlangıçta ilk index'tir.*/
int fifoIndex = 0;

/*	BubbleSort Thread Outputs	*/
int readsBubble = 0;
int writesBubble = 0;
int missBubble = 0;
int prBubble = 0;
int dpwBubble = 0;
int dprBubble = 0;

/*	QuickSort Thread Outputs	*/
int readsQuick = 0;
int writesQuick = 0;
int missQuick = 0;
int prQuick = 0;
int dpwQuick = 0;
int dprQuick = 0;

/*	Linear Search Thread Outputs	*/
int readsLinear = 0;
int writesLinear = 0;
int missLinear = 0;
int prLinear = 0;
int dpwLinear = 0;
int dprLinear = 0;

/*	Binary Search Thread Outputs	*/
int readsBinary = 0;
int writesBinary = 0;
int missBinary = 0;
int prBinary = 0;
int dpwBinary = 0;
int dprBinary = 0;

/*	Merge Thread Outputs	*/
int readsMerge = 0;
int writesMerge = 0;
int missMerge = 0;
int prMerge = 0;
int dpwMerge = 0;
int dprMerge = 0;

int memoryAccessCount = 0;

/*---------- PROGRAM ARGUMENTS INPUT TESTING ---------*/

int 
main(int argc, char* argv[]){
	if(argc != 8){
		printf("You should enter the 8 arguments for this program.\n");
		exit(1);
	}
	inputSettings(argv);
	return 0;
}


/*--- SETTER GETTER FUNCTION OF VIRTUAL ADDRESS ---*/

void 
set(unsigned int index, int value, char * tName){
	printf("%s\n",tName);
	int virtualpage = (index / frameSize);
	int offset = index % frameSize;

	if(strcmp(tName,"Fill") !=0){
		// önceki referansın'ın kaldırılması lazım artık yeni sayfaya referans veriyoruz..
		table[prerefindex].referenced = false;
		table[virtualpage].referenced = true;
		pageTableOperation(index, tName);
		// Fiziksel memori erişimi...
		physicalMemory[table[virtualpage].frameIndex  * frameSize + offset] = value;
		if(strcmp(tName,"Bubble Sort")==0)
			firstHalf[index] = value;
		else if(strcmp(tName,"Quick Sort")==0)
			secondHalf[index - ((numVirtual* frameSize)/2)] = value;
		memoryAccessCount++;
		if(memoryAccessCount % pageTablePrintInt == 0)	printPageTable();
		// Modified olmalıdır.
		table[virtualpage].modified = true;
		// Eski referanslanmış sayfamız artık bu.
		prerefindex = virtualpage;
	}
	// Yazmaları arttırma
	writeIncrement(tName);
}

int 
get(unsigned int index, char * tName){
	int virtualpage = (index / frameSize);
	int offset = index % frameSize;
	printf("%s\n",tName);

	table[prerefindex].referenced = false;
	table[virtualpage].referenced = true;

	pageTableOperation(index, tName);

	prerefindex = virtualpage;

	// Okumaları arttırma arttırma
	readIncrement(tName);

	// Fiziksel memori erişimi sayısı arttırıldı.
	memoryAccessCount++;
	if(memoryAccessCount % pageTablePrintInt == 0)	printPageTable();
	if(strcmp(tName,"Merge")==0){
		if(index < (numVirtual * frameSize))
			return firstHalf[index];
		else
			return secondHalf[index -(numVirtual * frameSize)];
	}
	else
		return 	physicalMemory[table[virtualpage].frameIndex * frameSize + offset];
}

void 
writeIncrement(char* tName){
	if(strcmp(tName,"Linear Search")==0){
		writesLinear++;
	}
	else if(strcmp(tName,"Binary Search")==0){
		writesBinary++;
	}
	else if(strcmp(tName,"Bubble Sort")==0){
		writesBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		writesQuick++;
	}
	else if(strcmp(tName,"Merge")==0){
		writesMerge++;
	}
}

void 
readIncrement(char* tName){
	if(strcmp(tName,"Linear Search")==0){
		readsLinear++;
	}
	else if(strcmp(tName,"Binary Search")==0){
		readsBinary++; 
	}
	else if(strcmp(tName,"Bubble Sort")==0){
		readsBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		readsQuick++;
	}
	else if(strcmp(tName,"Merge")==0){
		readsMerge++;
	}
}

void 
missIncrement(char* tName){
	if(strcmp(tName,"Linear Search")==0){
		missLinear++;
	}
	else if(strcmp(tName,"Binary Search")==0){
		missBinary++; 
	}
	else if(strcmp(tName,"Bubble Sort")==0){
		missBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		missQuick++;
	}
	else if(strcmp(tName,"Merge")==0){
		missMerge++;
	}

}

void 
replacementIncrement(char* tName){
	if(strcmp(tName,"Linear Search")==0){
		prLinear++;
	}
	else if(strcmp(tName,"Binary Search")==0){
		prBinary++; 
	}
	else if(strcmp(tName,"Bubble Sort")==0){
		prBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		prQuick++;
	}
	else if(strcmp(tName,"Merge")==0){
		prMerge++;
	}
}

void 
diskWriteIncrement(char* tName){
	if(strcmp(tName,"Linear Search")==0){
		dpwLinear++;
	}
	else if(strcmp(tName,"Binary Search")==0){
		dpwBinary++; 
	}
	else if(strcmp(tName,"Bubble Sort")==0){
		dpwBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		dpwQuick++;
	}
	else if(strcmp(tName,"Merge")==0){
		dpwMerge++;
	}
}

void 
diskReadIncrement(char* tName){
	if(strcmp(tName,"Linear Search")==0){
		dprLinear++;
	}
	else if(strcmp(tName,"Binary Search")==0){
		dprBinary++; 
	}
	else if(strcmp(tName,"Bubble Sort")==0){
		dprBubble++;
	}
	else if(strcmp(tName,"Quick Sort")==0){
		dprQuick++;
	}
	else if(strcmp(tName,"Merge")==0){
		dprMerge++;
	}
}

void 
printPageTable(){
	int i;
		printf("-------------PRINT PAGE TABLE CURRENT VALUES------------\n");
	for(i = 0; i< numVirtual; ++i){
		printf("                VIRTUAL PAGE NUMBER = %d                \n", i);
		printf("Present/Absent Bit: %s.\n", table[i].pa ? "1" : "0");
		if(table[i].pa ==true)
			printf("Matched Physical Frame Page Number = %d.\n", table[i].frameIndex);
		printf("Modified Bit: %s.\n", table[i].modified ? "1" : "0");
		printf("Referenced Bit: %s.\n", table[i].referenced ? "1" : "0");
		printf("---------------------------------------------------------\n");
	}
}

void 
pageTableOperation(int index, char* tName){
	int virtualpage = (index / frameSize);
	int offset = index % frameSize;
	int i;

	// Page fault olsun yada olmasın tüm bellekte sayfaların yaşları artar.
	increaseAges();

	// bilgi fiziksel bellekte...
	if(table[virtualpage].pa == false){
		// page fault kısmıdır.
		readPageFromFile(virtualpage, tName);
		// printf("Sanal sayfa %d  fiziksel belleğe yüklendi.\n",virtualpage);
		missIncrement(tName);
		table[virtualpage].pa = true;
	}
	else{
		// page fault yoksa lru algoritmasına göre ilk sıradaki eleman en sona alınır.
		giveTheSecondChance();
	}
}

void 
readPageFromFile(int page, char* tName){
	FILE * file;
	int value;
	int count = 0;
	int pagecount = 0;
	int real = 0;
	int virtualindex;
	// kaldıralacak virtual page'in index frame'i
	int pageindex;
	file = fopen(filename , "r");
	if (file) {
		if((pageindex = physicalIsFull()) == -1){
			pageindex = getRemovingFrameIndex(); 
			virtualindex = getVirtualIndex(pageindex);
			// eğer kaldırılacak virtual page değiştirilmişse dosyaya geri yüklenir yeni değeri.
			if(table[virtualindex].modified == true){
				// printf("Sanal sayfa %d değiştirildi. Diske geri yazıldı.\n", virtualindex);
				diskWriteIncrement(tName);
				loadPageToDisk(pageindex, virtualindex);
				// Memoride artık virtual page yok ve güncellendiği için modified false edilir.
				table[virtualindex].referenced = false;
				table[virtualindex].modified = false;
				table[virtualindex].pa = false;
				// Kaldırılacak sayfanın yaşı 0'lanır.
				ages[virtualindex] = 0;
			}
			// eğer kaldırılacak virtual page değiştirilmemişse
			else{			
				// printf("Sanal sayfa %d korunuyor. Diske yazma yok.\n", virtualindex);
				table[virtualindex].referenced = false;
				table[virtualindex].modified = false;
				table[virtualindex].pa = false;
				// Kaldırılacak sayfanın yaşı 0'lanır.
				ages[virtualindex] = 0;
			}
			replacementIncrement(tName);
		}
		else{
			// memoride artık tüm sayfalar yüklü....
			if(strcmp(algorithm,"SC") == 0 || strcmp(algorithm,"LRU") ==0)
				memoryQueue[queueIndex++] = page;
		}
	    while (fscanf(file, "%d", &value)!=EOF){
	    	if(count % frameSize == 0 && count!=0)
	    		pagecount++;
	    	if(pagecount == page){
	    		// bu page, fiziksel addrese yüklenir.
				physicalMemory[pageindex * frameSize + real] = value;
	    		real++;
	    	}
	    	else if(pagecount > page)
	    		break;
    	    count++;
	    }
		diskReadIncrement(tName);
	    // En eski page'in indexi güncellenir.
	    if(strcmp(algorithm,"FIFO") == 0)
		    fifoIndex = (fifoIndex + 1) % numPhysical;

		table[page].frameIndex = pageindex;

		// yeni sayfanın yaşı O'lanır.
		ages[page] = 0;
		// printf("table[%d] = %d.\n",page,table[page].frameIndex);

    	fclose(file);
	}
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

void 
increaseAges(){
	int i;
	for(i = 0; i < numVirtual; ++i){
		if(table[i].pa == true)
			ages[i]++;
	}
}

int 
findTheOldestAndDirtyPage(){
	int i;
	int oldestAge = 0;
	int result = -1;
	for(i = 0; i < numVirtual; ++i){
		if(table[i].pa == true && table[i].referenced == false){
			if(table[i].modified == false){
				if(ages[i] > oldestAge){
					oldestAge = ages[i];
					result = table[i].frameIndex;
				}
			}
			else{
				if(result == -1){
					if(ages[i] > oldestAge){
						oldestAge = ages[i];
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
	if(class_1 != -1)
		return table[class_1].frameIndex;
	if(class_2 != -1)
		return table[class_2].frameIndex;
	if(class_3 != -1)
		return table[class_3].frameIndex;
	return table[class_4].frameIndex;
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


/*	Boşta fiziksel frame yoksa -1, varsa boş index'i döndürür. */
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


/*---------- MEMORY MANAGEMENT OPERATIONS ---------*/
void 
memoryManagement(char* tableType){
	int i;

	/*	To create physical memory 	*/
	createPhysicalMemory();

	/*	To create virtual address space	*/
	createVirtualAddresses();

	/*	To create page table strucuture	*/
	createPageTable();

	remove(filename);
	/*	To fill the virtual addresses with random numbers	*/
	fillTheRandomsToVirtualAddress();

	/* Two threads sort the contents of virtual addresses */
	addressSortOperation();

	programRemovingFromMemory();

	/* Two threads search the contents of virtual addresses */
	addressSearchOperation();

	printf("Physical Memory \n");
	for(i=0; i < numPhysical * frameSize; ++i)
		printf("%d ",physicalMemory[i]);
	printf("\n");
}


void 
fillTheRandomsToVirtualAddress(){
	int i;
	int number;
	srand (1000);
	for(i = 0 ; i < numVirtual * frameSize; ++i){
		number = rand() % 10000;
		virtualAddress[i] = number;
		loadToDisk(number,i);
	}
}

void 
loadToDisk(int number, int index){
	FILE *fp;
	int i;
    fp = fopen(filename, "a"); 
    if(fp == NULL)
        exit(1);
    if(index%frameSize==0 && index !=0)
	    fprintf(fp, "\n");
    fprintf(fp, "%d ", number);
    fclose(fp);
}

void 
loadPageToDisk(int frameindex, int virtualindex){
	FILE *fp;
	int i;
    fp = fopen(filename, "r+");
    char c;

    if(fp == NULL)
        exit(1);

	i = 0;
	while(i < virtualindex){
		c = fgetc(fp);
		if(c=='\n')
			i++;
	}

    for(i = 0 ;i < frameSize; ++i)
	    fprintf(fp, "%d ", physicalMemory[(frameindex*frameSize) + i]);
  	fprintf(fp, "\n");
    fclose(fp);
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

void 
quickSortAlgorithm(int l, int h){
	int p;
    if (l < h){
        p = partitionPart(l, h);
        quickSortAlgorithm(l,p-1);
        quickSortAlgorithm(p+1,h);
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

void*
connectSortThread(void *ptr){
	int size = frameSize * numVirtual;
	int half = (frameSize * numVirtual) / 2;
	int i,j;
	for(i=0; i < half; ++i)
		virtualAddress[i] = get(i,"Merge");
	for(j=i; j < size ; ++j)
		virtualAddress[j] = get(j,"Merge");
}

void 
addressSortOperation(){
	pthread_t bubbleSort;
	pthread_t quickSort;
	pthread_t connect;
	int i,j;
	int size = frameSize * numVirtual;
	int half = (frameSize * numVirtual) / 2;
	clock_t t;
	double reelTime;

	firstHalf = malloc(half * sizeof(int));
	secondHalf = malloc((size - half) * sizeof(int));

	for(i=0; i < half; ++i)
		firstHalf[i] = virtualAddress[i];
	for(j=i; j < size ; ++j)
		secondHalf[j-i] = virtualAddress[j];

	free(virtualAddress);


	t = clock();
	pthread_create(&bubbleSort, NULL, bubbleSortThread, NULL);
	pthread_join(bubbleSort, NULL);
	t = clock() - t;
	reelTime = ((double)t) / CLOCKS_PER_SEC;
	printf("Bubble Sort thread number of reads = %d.\n",readsBubble);
	printf("Bubble Sort thread number of writes = %d.\n",writesBubble);
	printf("Bubble Sort thread number of page misses = %d.\n",missBubble);
	printf("Bubble Sort thread number of page replacement = %d.\n",prBubble);
	printf("Bubble Sort thread number of disk page writes = %d.\n",dpwBubble);
	printf("Bubble Sort thread number of disk page reads = %d.\n",dprBubble);
	printf("Bubble Sort thread estimated working set function = %f.\n", dprBubble/reelTime);

	t = clock();
	pthread_create(&quickSort, NULL, quickSortThread, NULL);
	pthread_join(quickSort, NULL);
	t = clock() - t;
	reelTime = ((double)t) / CLOCKS_PER_SEC;
	printf("Quick Sort thread number of reads = %d.\n",readsQuick);
	printf("Quick Sort thread number of writes = %d.\n",writesQuick);
	printf("Quick Sort thread number of page misses = %d.\n",missQuick);
	printf("Quick Sort thread number of page replacement = %d.\n",prQuick);
	printf("Quick Sort thread number of disk page writes = %d.\n",dpwQuick);
	printf("Quick Sort thread number of disk page reads = %d.\n",dprQuick);
	printf("Quick Sort thread estimated working set function = %f.\n",dprQuick/reelTime);

	virtualAddress = malloc(numVirtual * frameSize *sizeof(int));
	t = clock();
	pthread_create(&connect, NULL, connectSortThread, NULL);
	pthread_join(connect, NULL);
	t = clock() - t;
	reelTime = ((double)t) / CLOCKS_PER_SEC;
	printf("Merge thread number of reads = %d.\n",readsMerge);
	printf("Merge thread number of writes = %d.\n",writesMerge);
	printf("Merge thread number of page misses = %d.\n",missMerge);
	printf("Merge thread number of page replacement = %d.\n",prMerge);
	printf("Merge thread number of disk page writes = %d.\n",dpwMerge);
	printf("Merge thread number of disk page reads = %d.\n",dprMerge);
	printf("Merge thread estimated working set function = %f.\n",dprMerge/reelTime);

	free(firstHalf);
	free(secondHalf);
}


/*--------------- SEARCHING ALGORITHMS --------------*/

int 
linearSearchAlgorithm(int number){
	int i;
	int result = -1;
	for(i = 0;i < numVirtual * frameSize; i++){
		if(get(i,"Linear Search") == number){
			result = i;
			break;
		}
	}
	return result;
}

int 
binarySearchAlgorithm(int number, int l, int r){
	int m;
	int result = -1;
    if (r >= l) {
        m = l + (r - l) / 2;
        if (get(m,"Binary Search") == number)
            return number;
        if (get(m,"Binary Search") > number)
            return binarySearchAlgorithm(number, l, m - 1);
        return binarySearchAlgorithm(number, m + 1, r);
    }
    return result;
}

/*---------- SEARCHING THREADS OPERATIONS ---------*/

void* 
linearSearchThread(void* ptr){
	if(linearSearchAlgorithm(- 4)==-1 && linearSearchAlgorithm(- 21)==-1 && linearSearchAlgorithm(- 4223)==-1 
		&& 	linearSearchAlgorithm(- 33)==-1 && linearSearchAlgorithm(- 411)==-1){
		printf("-4 -21 -4223 -33 -411 sayıları dizide bulunamadı.\n");
	}
    pthread_exit(NULL);
}

void* 
binarySearchThread(void* ptr){
    int size = frameSize * numVirtual;
    if(binarySearchAlgorithm(-321, 0, size - 1)==-1 &&	binarySearchAlgorithm(-43, 0, size - 1)==-1 &&	binarySearchAlgorithm(-855, 0, size - 1)==-1 
    	&& binarySearchAlgorithm(-98, 0, size - 1)==-1 && binarySearchAlgorithm(-311, 0, size - 1)==-1){
    	printf("-321 -43 -855 -98 -311 sayıları dizide bulunamadı.\n");
    }
    pthread_exit(NULL);
}

void 
addressSearchOperation(){
	pthread_t linearSearch;
	pthread_t binarySearch;	
	clock_t t;
	double reelTime;

	t = clock();
	pthread_create(&linearSearch, NULL, linearSearchThread, NULL);
	pthread_join(linearSearch, NULL);
	t = clock() - t;
	reelTime = ((double)t) / CLOCKS_PER_SEC;
	printf("Linear Search thread number of reads = %d.\n",readsLinear);
	printf("Linear Search thread number of writes = %d.\n",writesLinear);
	printf("Linear Search thread number of page misses = %d.\n",missLinear);
	printf("Linear Search thread number of page replacement = %d.\n",prLinear);
	printf("Linear Search thread number of disk page writes = %d.\n",dpwLinear);
	printf("Linear Search thread number of disk page reads = %d.\n",dprLinear);
	printf("Linear Search thread estimated working set function = %f.\n",dprLinear/reelTime);

	printf("------------------------------------------------------------------\n");

	t = clock();
	pthread_create(&binarySearch, NULL, binarySearchThread, NULL);
	pthread_join(binarySearch, NULL); 
	t = clock() - t;
	reelTime = ((double)t) / CLOCKS_PER_SEC;
	printf("Binary Search thread number of reads = %d.\n",readsBinary);
	printf("Binary Search thread number of writes = %d.\n",writesBinary);
	printf("Binary Search thread number of page misses = %d.\n",missBinary);
	printf("Binary Search thread number of page replacement = %d.\n",prBinary);
	printf("Binary Search thread number of disk page writes = %d.\n",dpwBinary);
	printf("Binary Search thread number of disk page reads = %d.\n",dprBinary);
	printf("Binary Search thread estimated working set function = %f.\n",dprBinary/reelTime);
}

/*---------- PROGRAM ARGUMENTS INPUT TESTING ---------*/

void inputSettings(char* argv[]){

	/*	Frame size, integer	*/
	checkIntegerCast("Frame size",argv[1],&frameSize);
	if(frameSize <= 0){
		printf("Negative or zero frame size! try again.\n");
		exit(1);
	}

	/*	Page frame, integer	*/	
	checkIntegerCast("Page frame",argv[2],&numPhysical);
	if(numPhysical <= 0){
		printf("Negative or zero frame page number! try again.\n");
		exit(1);
	}

	/*	Virtual page, integer	*/
	checkIntegerCast("Virtual page",argv[3],&numVirtual);
	if(numVirtual <= 0){
		printf("Negative or zero virtual page number! try again.\n");
		exit(1);
	}
	
	/*	Page Replacement Algorithm type, string	*/
	algorithmTest(argv[4]);
	
	/*	Page table type, string	*/	
	if(strcmp(argv[5],"REGULAR") != 0 && strcmp(argv[5],"INVERTED") != 0){
		printf("Invalid page table type!, try again.\n");
		printf("Write to work: REGULAR or INVERTED\n");
		exit(1);
	}
	
	/*	Interval of memory, integer	*/
	checkIntegerCast("Interval of memory", argv[6], &pageTablePrintInt);
	if(pageTablePrintInt <= 0){
		printf("Negative or zero range number! try again.\n");
		exit(1);
	}

	algorithm = argv[4];
	filename = argv[7];

	memoryManagement(argv[5]);
}

void 
checkIntegerCast(char definition[],char variable[],int* number){
	if(sscanf(variable,"%d",number)!=1){
		printf("%s is non integer value! try again.\n", definition);
		exit(1);
	}
}

void 
algorithmTest(char algo[]){
	int i;
	for(i = 0; i < 5; ++i){
		if(strcmp(algo,algorithms[i]) == 0)
			break;
	}
	if(i == 5){
		printf("Invalid page replacement algorithm type!, try again.\n");
		printf("Write to work: NRU, FIFO, SC, LRU or WSCLOCK\n");
		exit(1);
	}
}

/*---------- ARRAYS ALLOCATION OPERATIONS ---------*/

void 
createPhysicalMemory(){
	int i;
	physicalMemory = malloc(numPhysical * frameSize * sizeof(int));
	memoryQueue = malloc(numPhysical *  sizeof(int));
}

void 
createVirtualAddresses(){
	virtualAddress = malloc(numVirtual * frameSize *sizeof(int));
	ages = malloc(numVirtual * sizeof(int));
}


void 
createPageTable(){
	table = (PTable*) malloc (numVirtual * sizeof(PTable));
}


void	
programRemovingFromMemory(){
	int i,j;
	for(i = 0; i < numPhysical; ++i){
		for(j = 0; j < numVirtual; ++j){
			if(table[j].pa == true){
				loadPageToDisk(table[j].frameIndex,j);
				table[j].pa = false;
			}
		}
	}
}