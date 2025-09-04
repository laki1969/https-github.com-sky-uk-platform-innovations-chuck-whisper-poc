#pragma once

#include <vector>
#include <string>
#include "dam_defs.h"
#include <iostream>
#include <fstream>

using namespace std;


class TestUtils {
public:
    template<class T>
    static void dumpT(const std::string fileUrl, T* buf, int numberOfT) {
        std::ofstream file(fileUrl.c_str(), std::ios::out | std::ios::binary);
        for (int i = 0; i < numberOfT; i++) {
            file.write((char*)buf, sizeof(T));
            buf++;
        }
        file.close();
    }

    template<class T>
    static void getVectorFromFile(const std::string fileUrl, std::vector<T>& aOutputVector) {
        FILE* file;
        file = fopen(fileUrl.c_str(), "rb");
        assert(file);
        fseek(file, 0, SEEK_END); // Move the file pointer to the end of the file
        long int size = ftell(file); // Get the current file pointer position

        fseek(file, 0, SEEK_SET);
        size /= sizeof(T);
        aOutputVector.resize(size);
        fread(&(aOutputVector[0]), sizeof(T), size, file);
        fclose(file);
    };

    template<class T>
    static std::vector<T> getVectorFromFile(const std::string fileUrl) {
        FILE* file;

        file = fopen(fileUrl.c_str(), "rb");

        assert(file);

        fseek(file, 0, SEEK_END); // Move the file pointer to the end of the file
        long int size = ftell(file); // Get the current file pointer position

        if (size == 0)
            return std::vector<T>();

        fseek(file, 0, SEEK_SET);

        size /= sizeof(T);

        std::vector<T> outputVector;
        outputVector.resize(size);

        fread(&(outputVector[0]), sizeof(T), size, file);
      
        fclose(file);

        return outputVector;
    };

    template<class T>
    static bool compareT(const std::string fileUrl, const vector<T> &v2) {
       
        std::vector<T> fromFile = getVectorFromFile<T>(fileUrl);
        if (fromFile.size() == 2 && fromFile[1] == 0)
        {
            if (fromFile[0] != v2[0])
                return false;
            return true;
        }

        if (!compareVectors<T>(fromFile, v2))
        {
            int x = 0;
            x++;
            return false;
        }
        return true;
    }

    template<class T>
    static bool compareVectors(std::vector<T> v1, std::vector<T> v2, int aLen = -1) {
        if (aLen == -1) {
            if (v1.size() != v2.size()) {
                return false;
            }
        }

        for (int i = 0; i < aLen; i++) {
            if(!comparePair<T>(v1[i], v2[i]))
                return false;
        }
        return true;
    }

    template<class T>
    static bool comparePair(const T f1, const T f2) {
        T eps = (T)0.000002f;
        T temp = (T)fabs(f1 - f2);
        if (temp > eps)
            return false; //so we can break here
        return true;

    }

    template<class T>
    static void print_vector(std::vector<T> aVector, const char* aMsg = "") {
        cout << aMsg << endl;
        int c = 0;
        for (T e: aVector) {
            cout << e << " ";
            if (++c == 16)
                cout << endl;
        }
        cout << endl;

    }
};

