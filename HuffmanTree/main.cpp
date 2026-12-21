#include <iostream>
#include <string>
#include <new>
#include <cstdio>

using namespace std;

//-----Tree node structure-----

struct TreeNode {
	int data;
	char ch;
	TreeNode* right;
	TreeNode* left;

	TreeNode(int d = 0, char c = '\0') {
		data = d;
		ch = c;
		right = nullptr;
		left = nullptr;
	}
};

//-----Heap class implementation-----


class Heap {
	TreeNode** arr;
	int size;
	int capacity;

	int getLeftChild(int p) {
		return 2 * p + 1;
	}
	int getRightChild(int p) {
		return 2 * p + 2;
	}
	int getParent(int c) {
		return (c - 1) / 2;
	}
	bool hasLeftChild(int p) {
		return getLeftChild(p) < size;
	}
	bool hasRightChild(int p) {
		return getRightChild(p) < size;
	}
	bool hasParent(int c) {
		return getParent(c) >= 0 && c > 0;
	}

	void ensureHeapCapacity() {
		if (size < capacity)
			return;

		TreeNode** newArr = new (nothrow)TreeNode * [capacity * 2];

		if (newArr != nullptr) {
			capacity *= 2;

			for (int i = 0; i < size; i++) {
				newArr[i] = arr[i];
			}
			delete[]arr;
			arr = newArr;
		}
	}

	void swap(int a, int b) {
		TreeNode* temp = arr[a];
		arr[a] = arr[b];
		arr[b] = temp;
	}

	void heapifyUp() {
		int index = size - 1;
		while (hasParent(index) && arr[getParent(index)]->data > arr[index]->data) {
			swap(getParent(index), index);
			index = getParent(index);
		}
	}

	void heapifyDown() {
		int index = 0;
		while (hasLeftChild(index)) {
			int smallest = getLeftChild(index);
			if (hasRightChild(index) && arr[getRightChild(index)]->data < arr[smallest]->data) {
				smallest = getRightChild(index);
			}
			if (arr[index]->data < arr[smallest]->data) {
				break;
			}
			swap(index, smallest);
			index = smallest;
		}
	}

public:
	Heap() {
		size = 0;
		capacity = 10;
		arr = new(nothrow)TreeNode * [capacity];
	}

	~Heap() {
		delete[]arr;
	}

	int Size() {
		return size;
	}

	void Add(TreeNode* item) {
		ensureHeapCapacity();

		arr[size] = item;
		size++;

		heapifyUp();
	}

	bool Poll(TreeNode** item = nullptr) {
		if (size == 0) {
			return false;
		}

		if (item != nullptr) {
			*item = arr[0];
		}

		arr[0] = arr[size - 1];
		size--;
		heapifyDown();

		return true;
	}
};

//shows character readably
string CharName(int c){
	if (c > 32 && c < 127)
		return string(1, (char)c);
	if (c == 32)
		return "space";
	return "ASCII " + to_string(c);
}

string CleanPath(string path) {
	//remove quotes if user added them
	if (path.size() >= 2 && path[0] == '"' && path[path.size() - 1] == '"')
		path = path.substr(1, path.size() - 2);
	return path;
}

//-----Huffman tree class implementation-----


class HuffmanTree {
	TreeNode* root;
	string codes[256]; //binary codes for each character
	long compressedBytes; //size of last file written by Encode

	void destroyTree(TreeNode* recNode) {
		if (recNode == nullptr) {
			return;
		}
		destroyTree(recNode->left);
		destroyTree(recNode->right);
		delete recNode;
	}

	//traverse tree, left edge = 0, right edge = 1, leaves hold characters
	void GenerateCodes(TreeNode* recNode, string code) {
		if (recNode == nullptr)
			return;

		if (recNode->left == nullptr && recNode->right == nullptr) {
			if (code == "") {
				code = '0'; //only one character in the file
			}

			codes[(unsigned char)recNode->ch] = code;
			return;
		}
		GenerateCodes(recNode->left, code + "0");
		GenerateCodes(recNode->right, code + "1");
	}

public:
	HuffmanTree() { 
		root = nullptr;
		compressedBytes = 0;
	}
	~HuffmanTree() { destroyTree(root); }

	void Build(char chars[], int freqs[], int size) {
		//if file is empty, program doesnt crash
		if (size == 0) {
			return;
		}

		Heap h;

		//one leaf per character
		for (int i = 0; i < size; i++)
			h.Add(new TreeNode(freqs[i], chars[i]));

		//merge two smallest until only one node remains
		while (h.Size() > 1) {
			TreeNode* a;
			TreeNode* b;
			h.Poll(&a);
			h.Poll(&b);

			TreeNode* parent = new TreeNode(a->data + b->data);
			parent->left = a;
			parent->right = b;
			h.Add(parent);
		}

		//last node is the tree's root
		h.Poll(&root);

		//Traverse tree to generate codes for each character
		GenerateCodes(root, "");
	}

	void PrintCodes() {
		bool any = false;
		for (int i = 0; i < 256; i++)
		{
			if (codes[i] != "")
			{
				cout << (char)i << " : " << codes[i] << endl;
				any = true;
			}
		}
		if (!any)
			cout << "Nothing to encode." << endl;
	}

	//Encode the input file into .com file
	//Bits are packed 8 per byte, last byte padded with 0 bits
	//Returns number of padding bits (0-7), or -1 if file cannot be opened
	int Encode(string& inPath, string& comPath) {
		FILE* in = fopen(inPath.c_str(), "rb");
		if (in == nullptr)
			return -1;

		FILE* out = fopen(comPath.c_str(), "wb");	//binary mode: no new line translation
		if (out == nullptr) {
			fclose(in);
			return -1;
		}

		unsigned char current = 0;	//byte being filled
		int bitsUsed = 0;	//how many bits in 'current' are filled
		compressedBytes = 0;

		int c;
		while ((c = fgetc(in)) != EOF) {
			string& code = codes[c];
			for (int i = 0; i < (int)code.size(); i++) {
				current = (unsigned char)((current << 1) | (code[i] - '0'));
				bitsUsed++;

				if (bitsUsed == 8) {
					fputc(current, out);
					compressedBytes++;
					current = 0;
					bitsUsed = 0;
				}
			}
		}

		//final incomplete byte: shift bits to left and pad the rest with 0s
		int padBits = 0;
		if (bitsUsed > 0) {
			padBits = 8 - bitsUsed;
			current = (unsigned char)(current << padBits);
			fputc(current, out);
			compressedBytes++;
		}

		fclose(in);
		fclose(out);
		return padBits;
	}

	long GetCompressedSize() {
		return compressedBytes;
	}


	//Save the codes. one line per character, format: <ASCII code> <binary code>

	bool SaveCodes(string& codPath, int padBits) {
		FILE* f = fopen(codPath.c_str(), "w");
		if (f == nullptr)
			return false;

		fprintf(f, "%d\n", padBits);

		for (int i = 0; i < 256; i++) {
			if (codes[i] != "") {
				fprintf(f, "%d %s\n", i, codes[i].c_str());
			}
		}
		fclose(f);
		return true;
	}

	//read a .cod file and load the codes into the codes array.
	//returns number of codes loaded, or -1 if file cannot be opened
	int LoadCodes(string& codPath, string codes[256], int& padBits) {
		FILE* f = fopen(codPath.c_str(), "r");
		if (f == nullptr)
			return -1;

		if (fscanf(f, "%d", &padBits) != 1) {
			fclose(f);
			return -1;
		}

		for (int i = 0; i < 256; i++)
			codes[i] = "";

		int loaded = 0;
		int ascii;
		char bits[300];
		while (fscanf(f, "%d %299s\n", &ascii, bits) == 2) {
			if (ascii >= 0 && ascii < 256) {
				codes[ascii] = bits;
				loaded++;
			}
		}
		fclose(f);
		return loaded;
	}
};

int main() {
	//ask for file path and open file

	string path;
	cout << "Enter pathway of file: " << endl;
	getline(cin, path);

	path = CleanPath(path);

	//opens file from user computer
	FILE* in = fopen(path.c_str(), "r");

	if (in == nullptr) {
		cout << "Cant open the file" << endl;
		return 1;
	}

	//counts every letter 

	int freqCount[256] = { 0 };
	int c;
	long total = 0;
	while ((c = fgetc(in)) != EOF) {
			freqCount[c]++;
			total++;
	}
	fclose(in);

	//writes frequency table + collects for tree
	FILE* out = fopen("frequency.txt", "w");

	if (out == nullptr) {
		cout << "Could not create frequency.txt" << endl;
		return 1;
	}

	char chars[256];
	int freqs[256];
	int n = 0;

	for (int i = 0; i < 256;i++) {
		if (freqCount[i] > 0) {
			fprintf(out, "%s  %d\n", CharName(i).c_str(), freqCount[i]);
			chars[n] = (char)i;
			freqs[n] = freqCount[i];
			n++;
		}
	}
	fclose(out);

	if (n == 0)
		cout << "There are no letters, frequency.txt is empty" << endl;
	else
		cout << ("Frequencies are saved to frequency.txt") << endl;

	//builds huffman tree from table 

	HuffmanTree t;
	t.Build(chars, freqs, n);

	//encode file: document.txt -> document.txt.com

	string comPath = path + ".com";
	int padBits = t.Encode(path, comPath);
	if (padBits < 0) {
		cout << "Cannot create the compressed file." << endl;
		return 1;
	}
	cout << "Compressed file saved to " << comPath << endl;

	//save codes next to input: document.txt -> document.txt.cod

	string codPath = path + ".cod";
	if (!t.SaveCodes(codPath, padBits)) {
		cout << "Cannot save codes to file." << endl;
		return 1;
	}
	cout << "Codes are saved to " << codPath << endl;

	//compare sizes
	cout << "Original size:   " << total << " bytes" << endl;
	cout << "Compressed size: " << t.GetCompressedSize() << " bytes" << endl;
	cout << "Padding bits in last byte: " << padBits << endl << endl;


	//prove the .cod file is reusable by loading it into a new tree and printing the codes

	string loaded[256];
	int loadedPad = 0;
	int count = t.LoadCodes(codPath, loaded, loadedPad);
	cout << "Reloaded: " << count << " codes from the .cod file (padding = " << loadedPad << "):" << endl;
	for (int i = 0; i < 256; i++) {
		if (loaded[i] != "") {
			cout << CharName(i) << " : " << loaded[i] << endl;
		}
	}

	return 0;
}