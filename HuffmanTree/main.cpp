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
string CharName(int c) {
	if (c > 32 && c < 127)
		return string(1, (char)c);
	if (c == 32)
		return "space";
	return "ASCII " + to_string(c);
}

//removes the quotes from Windows adds with "Copy as path"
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

	//gives a copy of the codes (used to remember them for .cod file)
	void CopyCodes(string out[256]) {
		for (int i = 0; i < 256; i++) {
			out[i] = codes[i];
		}
	}
};

//free decoding tree
void DestroyDecodeTree(TreeNode* recNode) {
	if (recNode == nullptr) {
		return;
	}
	DestroyDecodeTree(recNode->left);
	DestroyDecodeTree(recNode->right);
	delete recNode;
}

//-----Compression Rounds-----

//the file is compressed again and again, by a maximum 5 times
const int maxRounds = 5;

//everything needed to reverse ONE compression round
struct RoundInfo {
	int padBits;	//padding bits in the last byte of this round's output
	string codes[256];	//codes[c] = binary code used for the byte c in this round

	RoundInfo() {
		padBits = 0;
	}
};

//Save all rounds in the .cod file 
//First line: number of rounds. Then for each round, in order they were applied:
//	"<padding bits> <number of codes>" followed by one line per code: "<ASCII code> <binary code>"
bool SaveRounds(string& codPath, RoundInfo rounds[], int roundCount) {
	FILE* f = fopen(codPath.c_str(), "w");
	if (f == nullptr)
		return false;

	fprintf(f, "%d\n", roundCount);

	for (int r = 0; r < roundCount; r++) {
		int numCodes = 0;
		for (int i = 0; i < 256; i++) {
			if (rounds[r].codes[i] != "")
				numCodes++;
		}
		
		fprintf(f, "%d %d\n", rounds[r].padBits, numCodes);
		for (int i = 0; i < 256; i++)
			if (rounds[r].codes[i] != "")
				fprintf(f, "%d %s\n", i, rounds[r].codes[i].c_str());
	}
	fclose(f);
	return true;
}

//Read .cod file. Returns false if it cannot be opened or is damaged
bool LoadRounds(string& codPath, RoundInfo rounds[], int& roundCount) {
	FILE* f = fopen(codPath.c_str(), "r");
	if (f == nullptr)
		return false;

	roundCount = 0;
	int count = 0;
	if (fscanf(f, "%d", &count) != 1 || count < 1 || count > maxRounds) {
		fclose(f);
		return false;
	}

	for (int r = 0; r < count; r++) {
		RoundInfo info;
		int numCodes = 0;
		if (fscanf(f, "%d %d", &info.padBits, &numCodes) != 2 || info.padBits < 0 || info.padBits > 7 || numCodes < 0 || numCodes > 256) {
			fclose(f);
			return false;
		}

		for (int k = 0; k < numCodes; k++) {
			int ascii;
			char bits[300];
			if (fscanf(f, "%d %299s", &ascii, bits) != 2 || ascii < 0 || ascii > 255) {
				fclose(f);
				return false;
			}
			info.codes[ascii] = bits;
		}
		rounds[roundCount++] = info;
	}
	fclose(f);
	return true;
}

//count how often every byte occurs in a file, returns false if the file cannot be opened
bool CountFrequencies(string& path, int freq[256], long& total) {
	FILE* in = fopen(path.c_str(), "rb");
	if (in == nullptr)
		return false;

	for (int i = 0; i < 256; i++)
		freq[i] = 0;
	total = 0;

	int c;
	while ((c = fgetc(in)) != EOF) {
		freq[c]++;
		total++;
	}
	fclose(in);
	return true;
}

//ONE Huffman compression round: inPath -> outPath
//Fills 'info' with what is needed to reverse the round and gives the sizes in bytes 
bool CompressRound(string& inPath, string& outPath, RoundInfo& info, long& inSize, long& outSize, bool saveFrequencies) {
	int freqCount[256];
	if (!CountFrequencies(inPath, freqCount, inSize)) {
		cout << "Cant open " << inPath << endl;
		return false;
	}

	//Collects the table for the tree (and writes frequency.txt in the first round)
	FILE* out = nullptr;
	if (saveFrequencies) {
		out = fopen("frequency.txt", "w");
		if (out == nullptr) {
			cout << "Could not create frequency.txt" << endl;
			return false;
		}
	}

	char chars[256];
	int freqs[256];
	int n = 0;

	for (int i = 0; i < 256; i++) {
		if (freqCount[i] > 0) {
			if (out != nullptr)
				fprintf(out, "%s %d\n", CharName(i).c_str(), freqCount[i]);
			chars[n] = (char)i;
			freqs[n] = freqCount[i];
			n++;
		}
	}
	if (out != nullptr) {
		fclose(out);
		if (n == 0)
			cout << "The file is empty, frequency.txt is empty" << endl;
		else
			cout << "Frequencies are saved to frequency.txt" << endl;
	}

	//builds Huffman tree from the table and encodes the file
	HuffmanTree t;
	t.Build(chars, freqs, n);

	string in = inPath;
	string comOut = outPath;
	int padBits = t.Encode(in, comOut);
	if (padBits < 0) {
		cout << "Cannot create " << outPath << endl;
		return false;
	}

	info.padBits = padBits;
	t.CopyCodes(info.codes);
	outSize = t.GetCompressedSize();
	return true;
}

//Reverse ONE round: reads inPath, decodes it with the codes of 'info' and writes outPath
//Returns false (and says why) if a file cannot be used or the data does not match the codes 
bool DecodeRound(string& inPath, string& outPath, RoundInfo& info, long& inSize, long& written) {
	written = 0;

	//open the file and get its size
	FILE* in = fopen(inPath.c_str(), "rb");
	if (in == nullptr) {
		cout << "Cannot open " << inPath << endl;
		return false;
	}
	fseek(in, 0, SEEK_END);
	inSize = ftell(in);
	fseek(in, 0, SEEK_SET);

	//rebuild the Huffman tree from the codes: 0 = left, 1 = right
	TreeNode* root = new TreeNode();
	bool ok = true;
	int numCodes = 0;
	for (int i = 0; i < 256 && ok; i++) {
		if (info.codes[i] == "")
			continue;

		numCodes++;
		TreeNode* node = root;
		for (int k = 0; k < (int)info.codes[i].size(); k++) {
			char bit = info.codes[i][k];
			if (bit != '0' && bit != '1') {
				ok = false;
				break;
			}
			TreeNode** next = (bit == '0') ? &node->left : &node->right;
			if (*next == nullptr)
				*next = new TreeNode();
			node = *next;
		}
		node->ch = (char)i;
	}

	if (inSize > 0 && numCodes == 0) {
		cout << "The .cod file has no codes for a round, cannot decompress" << endl;
		ok = false;
	}

	FILE* out = fopen(outPath.c_str(), "wb");
	if (out == nullptr) {
		cout << "Cannot create " << outPath << endl;
		DestroyDecodeTree(root);
		fclose(in);
		return false;
	}

	//decode bit by bit 
	TreeNode* node = root;
	for (long b = 0; b < inSize && ok; b++) {
		int byte = fgetc(in);

		//last byte contains padding bits that must be ignored
		int bitsInByte = 8;
		if (b == inSize - 1)
			bitsInByte = 8 - info.padBits;

		for (int k = 0; k < bitsInByte; k++) {
			int bit = (byte >> (7 - k)) & 1;
			node = bit ? node->right : node->left;

			if (node == nullptr) {	//path does not exist in tree
				ok = false;
				break;
			}
			if (node->left == nullptr && node->right == nullptr) {	//reached leaf
				fputc((unsigned char)node->ch, out);
				written++;
				node = root;
			}
		}
	}

	if (node != root)	//ended in the middle of a code
		ok = false;

	fclose(in);
	fclose(out);
	DestroyDecodeTree(root);

	if (!ok)
		cout << "The .com or .cod file is damaged" << endl;
	return ok;
}

//Decompress: document.txt.com + documenmt.txt.cod -> document.txt
//Only .com and .cod files are needed to decompress, original file is not needed
int DecompressFile(string path) {
	//Checks if file is .com
	if (path.size() <= 4 || path.substr(path.length() - 4) != ".com") {
		cout << "Invalid file format. Please select a .com file." << endl;
		return 1;
	}
	string ogPath = path.substr(0, path.length() - 4);
	string codPath = ogPath + ".cod";

	//Reads number of rounds + the codes of every round in the .cod file
	RoundInfo rounds[maxRounds];
	int numRounds = 0;
	if (!LoadRounds(codPath, rounds, numRounds)) {
		cout << "Cannot read " << codPath << " (missing or damaged)" << endl;
		return 1;
	}

	//open compressed file and get its size
	FILE* test = fopen(path.c_str(), "rb");
	if (test == nullptr) {
		cout << "Cannot open .com file." << endl;
		return 1;
	}
	fclose(test);

	//Replace existing file with users permission
	FILE* Exist = fopen(ogPath.c_str(), "rb");
	if (Exist != nullptr) {
		fclose(Exist);
		cout << "File " << ogPath << " already exists. Do you want to overwrite it? (y/n): ";
		char choice;
		cin >> choice;
		cin.ignore(); // Clear the newline character from the input buffer
		if (choice != 'y' && choice != 'Y') {
			cout << "Decompression cancelled." << endl;
			return 1;
		}
	}

	//undo the rounds from the last one to the first one 
	//Every step is written to a temp file, so failure never destroys an existing file
	cout << "The file was compressed in " << numRounds << " round(s). Reversing them..." << endl;

	string current = path; //file that is decoded next
	long written = 0;
	bool ok = true;

	for (int r = numRounds; r >= 1 && ok; r--) {
		string target = (r == 1) ? ogPath + ".tmp" : ogPath + ".undo" + to_string(r) + ".tmp";
		long inSize = 0;

		ok = DecodeRound(current, target, rounds[r - 1], inSize, written);

		if (current != path)	//the result of the previous step is no longer needed
			remove(current.c_str());

		if (!ok) {
			remove(target.c_str());
			break;
		}
		cout << " Undid round " << r << ": " << inSize << " -> " << written << " bytes" << endl;
		current = target;
	}

	if (!ok) {
		cout << "Decompression failed" << endl;
		return 1;
	}

	// the last temp file becomes the original file name 
	remove(ogPath.c_str());
	if (rename(current.c_str(), ogPath.c_str()) != 0) {
		cout << "Could not save " << ogPath << endl;
		return 1;
	}

	cout << "Decompressed " << written << " bytes to " << ogPath << endl;
	return 0;
 }

//Compress document.txt -> document.txt.com + document.txt.cod
//Round 1 is the normal Huffman compression, then the result is compressed again automatically
//up to maxRounds rounds in total. Every extra round is only kept if the file becomes smaller 
int CompressFile(string path) {
	//opens file from user computer
	FILE* test = fopen(path.c_str(), "rb");

	if (test == nullptr) {
		cout << "Cant open the file" << endl;
		return 1;
	}
	fclose(test);

	//counts every letter 

	RoundInfo rounds[maxRounds];
	int roundCount = 0;
	string current = path;		//the file that the next round compresses
	long ogSize = 0;
	long finalSize = 0;
	bool reachedMax = false;

	for (int r = 1; r <= maxRounds; r++) {
		string next = path + ".round" + to_string(r) + ".tmp";
		RoundInfo info;
		long inSize = 0, outSize = 0;

		if (!CompressRound(current, next, info, inSize, outSize, r == 1)) {
			remove(next.c_str());
			if (current != path)
				remove(current.c_str());
			return 1;
		}
		if (r == 1)
			ogSize = inSize;

		//the first round is always kept, the next ones only if they make the file smaller 
		if (r > 1 && outSize >= inSize) {
			cout << "Round " << r << ": " << inSize << "->" << outSize << " bytes, no gain. Stopping." << endl;
			remove(next.c_str());
			break;
		}

		cout << "Round " << r << ": " << inSize << "->" << outSize << " bytes" << endl;
		rounds[roundCount++] = info;

		if (current != path)	//the previous round's file is no longer needed 
			remove(current.c_str());
		current = next;
		finalSize = outSize;

		if (outSize == 0)	//nothing left that could be compressed
			break;
		if (r == maxRounds)
			reachedMax = true;
	}
	if (reachedMax)
		cout << "Reached maximum of " << maxRounds << " rounds." << endl;

	//the result of the last successful round becomes document.txt.com
	string comPath = path + ".com";
	remove(comPath.c_str());
	if (rename(current.c_str(), comPath.c_str()) != 0) {
		cout << "Cannot create the compressed file." << endl;
		remove(current.c_str());
		return 1;
	}
	cout << "Compressed file saved to: " << comPath << endl;

	//the result of the last successful round becomes document.txt -> document.txt.cod
	string codPath = path + ".cod";
	if (!SaveRounds(codPath, rounds, roundCount)) {
		cout << "Cannot save codes to file." << endl;
		return 1;
	}
	cout << "Codes are saved to: " << codPath << endl;

	//compare sizes
	cout << "Original size: " << ogSize << " bytes" << endl;
	cout << "Compressed size: " << finalSize << " bytes" << endl;
	cout << "Compression rounds: " << roundCount << endl << endl;

	//prove .cod file is reusable by loading it again without the original file
	RoundInfo loaded[maxRounds];
	int loadedCount = 0;
	if (!LoadRounds(codPath, loaded, loadedCount)) {
		cout << "Could not read the .cod file back" << endl;
		return 1;
	}
	cout << "Reloaded: " << loadedCount << " round(s) from the .cod file" << endl;
	for (int r = 0; r < loadedCount; r++) {
		int numCodes = 0;
		for (int i = 0; i < 256; i++)
			if (loaded[r].codes[i] != "")
				numCodes++;
		cout << " Round " << (r + 1) << ": " << numCodes << " codes, padding = " << loaded[r].padBits << endl;
	}

	return 0;
}

void PrintUsage() {
	cout << "Usage:" << endl;
	cout << " HuffmanTree.exe -c inputfile		compress inputfile (creates inputfile.com and inputfile.cod)" << endl;
	cout << " HuffmanTree.exe -d filename.com	decompress filename.com (uses filename.cod, creates filename)" << endl;
	cout << "Run without arguments to use the menu." << endl;	
}

int main(int argc, char* argv[]) {
	//command line mode: HuffmanTree.exe -c inputfile / HuffmanTree.exe -d filename.com
	if (argc > 1) {
		string option = argv[1];

		if (argc == 3 && option == "-c") {
			return CompressFile(CleanPath(argv[2]));
		}
		if (argc == 3 && option == "-d") {
			return DecompressFile(CleanPath(argv[2]));
		}

		PrintUsage();
		return 1;
	}
	
	//no arguments: ask user with simple menu
	string choice;
	while (1) {
		printf("\n\n");
		cout << "==============================================================" << endl;
		cout << "  Huffman Compression" << endl;
		cout << "==============================================================" << endl;
		cout << "1) Compress file" << endl;
		cout << "2) Decompress a .com file" << endl;
		cout << "3) Exit" << endl;
		cout << "Choose: ";
		getline(cin, choice);

		string path;
		if (choice == "1") {
			cout << "Enter pathway of file: " << endl;
			getline(cin, path);
			CompressFile(CleanPath(path));
		}
		else if (choice == "2") {
			cout << "Enter pathway of file: " << endl;
			getline(cin, path);
			DecompressFile(CleanPath(path));
		}
		else if (choice == "3") {
			return 0;
		}
		else {
			cout << "Invalid choice." << endl;
		}
	}
}