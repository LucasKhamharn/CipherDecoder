#include <cctype>
#include <cstdlib>
#include <fstream>
#include <iostream>
#include <sstream>
#include <string>
#include <vector>

#include "include/caesar_dec.h"
#include "include/caesar_enc.h"
#include "include/subst_dec.h"
#include "include/subst_enc.h"
#include "utils.h"

using namespace std;

std::mt19937 Random::rng;

const string ALPHABET = "ABCDEFGHIJKLMNOPQRSTUVWXYZ";

void printMenu();
void decryptSubstCipherFileCommand(const QuadgramScorer& scorer);

int main() {
  Random::seed(time(NULL));

  ifstream dictFile("dictionary.txt");
  vector<string> dict;
  string word;
  while (getline(dictFile, word)) {
    dict.push_back(word);
  }
  dictFile.close();

  ifstream quadgramsFile("english_quadgrams.txt");
  vector<string> quadgrams;
  vector<int> counts;
  string line;
  while (getline(quadgramsFile, line)) {
    size_t commaPos = line.find(',');
    string quadgram = line.substr(0, commaPos);
    int count = stoi(line.substr(commaPos + 1));
    quadgrams.push_back(quadgram);
    counts.push_back(count);
  }
  quadgramsFile.close();
  QuadgramScorer scorer(quadgrams, counts);

  string command;

  cout << "Welcome to Ciphers!" << endl;
  cout << "-------------------" << endl;
  cout << endl;

  do {
    printMenu();
    cout << endl << "Enter a command (case does not matter): ";

    getline(cin, command);
    cout << endl;

    if (command == "R" || command == "r") {
      string seed_str;
      cout << "Enter a non-negative integer to seed the random number "
              "generator: ";
      getline(cin, seed_str);
      Random::seed(stoi(seed_str));
    } else if (command == "C" || command == "c") {
      caesarEncryptCommand();
    } else if (command == "D" || command == "d") {
      caesarDecryptCommand(dict);
    } else if (command == "A" || command == "a") {
      applyRandSubstCipherCommand();
    } else if (command == "E" || command == "e") {
      computeEnglishnessCommand(scorer);
    } else if (command == "S" || command == "s") {
      decryptSubstCipherCommand(scorer);
    } else if (command == "F" || command == "f") {
      decryptSubstCipherFileCommand(scorer);
    }
    cout << endl;

  } while (!(command == "x" || command == "X") && !cin.eof());

  return 0;
}

void printMenu() {
  cout << "Ciphers Menu" << endl;
  cout << "------------" << endl;
  cout << "C - Encrypt with Caesar Cipher" << endl;
  cout << "D - Decrypt Caesar Cipher" << endl;
  cout << "E - Compute English-ness Score" << endl;
  cout << "A - Apply Random Substitution Cipher" << endl;
  cout << "S - Decrypt Substitution Cipher from Console" << endl;
  cout << "F - Decrypt Substitution Cipher from File" << endl;
  cout << "R - Set Random Seed for Testing" << endl;
  cout << "X - Exit Program" << endl;
}

#pragma region CaesarEnc

char rot(char c, int amount) {
  int pos = ALPHABET.find(c);
  int newPos = (pos + amount) % 26;
  return ALPHABET[newPos];
}

string rot(const string& line, int amount) {
  string result = "";
  for (char c : line) {
    if (isalpha(c)) {
      result += rot(toupper(c), amount);
    } else if (isspace(c)) {
      result += c;
    }
  }
  return result;
}

void caesarEncryptCommand() {
  cout << "Enter the text to encrypt: ";
  string text;
  getline(cin, text);

  cout << "Enter the number of characters to rotate by: ";
  string amountStr;
  getline(cin, amountStr);
  int amount = stoi(amountStr);

  cout << rot(text, amount) << endl;
}

#pragma endregion CaesarEnc

#pragma region CaesarDec

void rot(vector<string>& strings, int amount) {
  for (string& s : strings) {
    s = rot(s, amount);
  }
}

string clean(const string& s) {
  string result = "";
  for (char c : s) {
    if (isalpha(c)) {
      result += toupper(c);
    }
  }
  return result;
}

vector<string> splitBySpaces(const string& s) {
  vector<string> result;
  istringstream iss(s);
  string word;
  while (iss >> word) {
    result.push_back(clean(word));
  }
  return result;
}

string joinWithSpaces(const vector<string>& words) {
  if (words.empty()) {
    return "";
  }
  string result = words[0];
  for (size_t i = 1; i < words.size(); i++) {
    result += " " + words[i];
  }
  return result;
}

int numWordsIn(const vector<string>& words, const vector<string>& dict) {
  int count = 0;
  for (const string& word : words) {
    if (find(dict.begin(), dict.end(), word) != dict.end()) {
      count++;
    }
  }
  return count;
}

void caesarDecryptCommand(const vector<string>& dict) {
  string text;
  cout << "Enter the text to decrypt: ";
  getline(cin, text);

  bool foundDecryption = false;

  for (int i = 0; i < 26; i++) {
    string candidate = rot(text, i);
    vector<string> rotatedWords = splitBySpaces(candidate);
    int numWords = numWordsIn(rotatedWords, dict);

    if (numWords * 2 > rotatedWords.size()) {
      cout << joinWithSpaces(rotatedWords) << endl;
      foundDecryption = true;
    }
  }

  if (!foundDecryption) {
    cout << "No good decryptions found" << endl;
  }
}

#pragma endregion CaesarDec

#pragma region SubstEnc

string applySubstCipher(const vector<char>& cipher, const string& s) {
  string result = "";
  for (const char c : s) {
    if (isalpha(c)) {
      char upperC = toupper(c);
      size_t pos = ALPHABET.find(upperC);
      result += cipher[pos];
    } else {
      result += c;
    }
  }
  return result;
}

void applyRandSubstCipherCommand() {
  string text;
  cout << "Enter text to encrypt: ";
  getline(cin, text);

  vector<char> cipher = genRandomSubstCipher();
  string encrypted = applySubstCipher(cipher, text);

  cout << encrypted << endl;
}

#pragma endregion SubstEnc

#pragma region SubstDec

double scoreString(const QuadgramScorer& scorer, const string& s) {
  string cleanedS = clean(s);
  double totalScore = 0.0;
  for (size_t i = 0; i <= cleanedS.length() - 4; i++) {
    string quadgram = cleanedS.substr(i, 4);
    totalScore += scorer.getScore(quadgram);
  }
  return totalScore;
}

void computeEnglishnessCommand(const QuadgramScorer& scorer) {
  string text;
  cout << "Enter a string for scoring: ";
  getline(cin, text);

  string cleanedText = clean(text);
  double score = scoreString(scorer, cleanedText);

  cout << score << endl;
}

vector<char> hillClimb(const QuadgramScorer& scorer, const string& ciphertext) {
  vector<char> key = genRandomSubstCipher();
  string decrypted = applySubstCipher(key, ciphertext);
  double currentScore = scoreString(scorer, clean(decrypted));
  int fails = 0;
  while (fails < 1000) {
    int pos1 = Random::randInt(25);
    int pos2 = Random::randInt(25);
    while (pos2 == pos1) {
      pos2 = Random::randInt(25);
    }

    swap(key[pos1], key[pos2]);
    string newDecrypted = applySubstCipher(key, ciphertext);
    double newScore = scoreString(scorer, clean(newDecrypted));

    if (newScore > currentScore) {
      currentScore = newScore;
      fails = 0;
    } else {
      swap(key[pos1], key[pos2]);
      fails++;
    }
  }

  return key;
}

vector<char> decryptSubstCipher(const QuadgramScorer& scorer,
  const string& ciphertext) {
  string cleanedCiphertext = clean(ciphertext);
  double bestScore = -1e9;
  vector<char> bestKey;


  for (int i = 0; i < 25; i++) {
    vector<char> key = hillClimb(scorer, ciphertext);
    string decryptedText = applySubstCipher(key, ciphertext);
    string cleanedText = clean(decryptedText);
    double score = scoreString(scorer, cleanedText);

    if (score > bestScore) {
      bestScore = score;
      bestKey = key;
    }
  }

  return bestKey;
}

void decryptSubstCipherCommand(const QuadgramScorer& scorer) {
  string ciphertext;
  cout << "Enter the ciphertext to decrypt: ";
  getline(cin, ciphertext);

  for (char& c : ciphertext) {
    if (isalpha(c)) {
      c = toupper(c);
    }
  }

  vector<char> key = decryptSubstCipher(scorer, ciphertext);
  string decryptedText = applySubstCipher(key, ciphertext);

  cout << decryptedText << endl;
}

void decryptSubstCipherFileCommand(const QuadgramScorer& scorer) {
  string inputFileName, outputFileName;
  cout << "Enter the filename to decrypt: ";
  getline(cin, inputFileName);

  ifstream inputFile(inputFileName);
  stringstream buffer;
  buffer << inputFile.rdbuf();
  string ciphertext = buffer.str();
  inputFile.close();

  vector<char> best_cipher = decryptSubstCipher(scorer, ciphertext);
  string text = applySubstCipher(best_cipher, ciphertext);

  cout << "Enter the filename to write the decrypted text to: ";
  getline(cin, outputFileName);
  ofstream outputFile(outputFileName);
  outputFile << text;
  outputFile.close();
}

#pragma endregion SubstDec