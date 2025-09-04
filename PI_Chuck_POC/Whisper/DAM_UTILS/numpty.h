#pragma once
#include  <cassert>

#include "dam_defs.h"
using namespace std;

class NumptyShape : public std::vector<int> {
public:
	NumptyShape() : std::vector<int>() {

	}

	NumptyShape(const std::vector<int>& v) : std::vector<int>(v) {

	}

    NumptyShape(NumptyShape& aOther) {
        set(aOther);
    }

    NumptyShape(const NumptyShape& aOther) {
        set(aOther);
    }

    void set(const NumptyShape& aSrc) {
        this->clear();
        for (int d : aSrc)
            this->push_back(d);
    }

	const std::vector<int>& std_vector() const {
		return *this;
	}

	int elements() {
		int s = 1;
		for (int i = 0; i < this->size(); i++) {
			s *= this->at(i);
		}
		return s;
	}

	int& operator [](int idx)  {
		if (idx < 0)
			return this->at(this->size() + idx);
		return this->at(idx);
	}

	int row_length(int aDepth) {
		assert(aDepth < size());

		if (size() == 1)
			return 1;

		int length = 1;
		for (int i = aDepth + 1; i < size(); i++) {
			length *= this->at(i);
		}

		return length;
	}
};

template<class T>
class Numpty : public std::vector<T>
{
public:
    Numpty<T>() : std::vector<T>() {
    }

    Numpty<T>(std::vector <T> v) : std::vector<T>() {
        allocate(v);
    }

    void push_back( const T& value ) {
        assert(shape.size() < 2);
        std::vector<T>::push_back(value);
        shape.clear();
        shape.push_back(this->size());
    }

    void push_back( T&& value ) {
        assert(shape.size() < 2);
        std::vector<T>::push_back(value);
        shape.clear();
        shape.push_back(this->size());
    }

    void allocate(const std::vector<T>& aSource) {
        size_t s = aSource.size();
        this->resize(s);
        memcpy(this->data(), aSource.data(), s * sizeof(T));
        this->set_shape(s);
    }

    static void erase_first_elements(std::vector<T>& v, int n) {
        T* dst = v.data();
        T* src = dst;
        src += n;
        int elements_to_move = v.size() - n;
        memmove(dst, src, elements_to_move * sizeof(T));
        v.resize(v.size() - n);
    }

	NumptyShape shape;

	T* row_pointer_and_length(int aR0, int& aRowLength) {
		aRowLength = shape.row_length(0);
		T* p;
		p = this->data() + aR0 * aRowLength;
		return p;
	}

	T* row_pointer_and_length(int aR0, int aR1, int& aRowLength) {
		int r0 = shape.row_length(0);
		aRowLength = shape.row_length(1);

		T* p;
		p = this->data() + aR0 * r0 + aR1 * aRowLength;
		return p;
	}



	T& at_2d(int a, int b) {
		assert(this->shape.size() == 2);
		return this->at(a * shape[1] + b);
	}

	int length() { return this->size(); }
	
	void set_range(int aStart, int aFinish, T aValue) {
        void* v = this->data();
        T* p = (T*)v;
        p += aStart;
        for (int i = aStart; i < aFinish; i++) {
            *p++ = aValue;
        }

	//	for (int i = aStart; i < aFinish; i++) {
	//		this->at(i) = aValue;
	//	}
	}

	void set_range_from(int aStart, T aValue) {
		this->set_range(aStart, (int)this->size(), aValue);
	}

	void set_range_to(int aEnd, T aValue) {
		this->set_range(0, aEnd, aValue);
	}
	
	T max_in_range(int aStart, int aEnd, int* aIndex = nullptr) const {

        int index = 0;
        const void* v = this->data();
        T* p = (T*)v;
        p += aStart;

		T max = -100000.0; //std::numeric_limits<T>::lowest();  <------ this doesn't work for _Float16

		for (int i = aStart; i < aEnd; i++) {
            if (*p > max) {
                max = *p;
                index = i;
            }
            p++;
        }
		//	if (this->at(i) > max) {
	//			max = this->at(i);
	//			index = i;
	//		}
		//}

		if (aIndex != nullptr) {
			*aIndex = index;
		}

		return max;
	}

	T max() const {
		return this->max_in_range(0, (int)this->size());
	}

	T max_to(int aEnd) const {
		return this->max_in_range(0, aEnd);
	}

	T max_from(int aStart) const {
		return this->max_in_range(aStart, (int)this->size());
	}

    void copy_range(Numpty<T>& aDst, int aStart, int aEnd) const {
        int count = aEnd - aStart;
        aDst.resize(count);
        const void* v = this->data();
        T* p = (T*)v;
        p += aStart;

        for (int i = 0; i < count; i++) {
            aDst[i] = *p++;
        }
    }

	int argmax() const {
		int index;
		T v = this->max_in_range(0, (int)this->size(), &index);
		return index;
	}

	void repeat(Numpty<T>& aDestVector, int n, bool aSame = false) const {
		int s = this->size();
		int newSize = n * s;
		aDestVector.resize(newSize);
		const T* src = this->data();

		int first = aSame ? 1 : 0;

		for (int i = first; i < n; i++) {
			T* d = aDestVector.data();
			d += s * i;
			memcpy((void*)d, (void*)src, s * sizeof(T));
		}

		aDestVector.shape = this->shape;
		aDestVector.shape[0] *= n;
	}

	void repeat(int n) {
		return repeat(*this, n, true);
	}



	std::vector<T>& std_vector(){
		return *this;
	}

	void set_shape(int a) {
		shape.clear();
		shape.push_back(a);
	}

	void set_shape(int a, int b) {
		shape.clear();
		shape.push_back(a);
		shape.push_back(b);
	}

	void set_shape(int a, int b, int c) {
		if (this->size() > 0)
			assert(a * b * c == this->size());
		shape.clear();
		shape.push_back(a);
		shape.push_back(b);
		shape.push_back(c);
	}

	void set_shape(int a, int b, int c, int d) {
		if (this->size() > 0) {
            if (a * b * c * d != this->size()) {
                int x = 0;
                x++;
            }
        }

		shape.clear();
		shape.push_back(a);
		shape.push_back(b);
		shape.push_back(c);
		shape.push_back(d);
	}

    void set_shape(const NumptyShape& aSrc) {
        shape.clear();
        for (int d : aSrc)
            shape.push_back(d);
    }

	static Numpty<T> zeros(NumptyShape aShape) {
		Numpty<T> h;
		h.resize(aShape.elements());
		std::fill(h.begin(), h.end(), (T)0);
		h.shape = aShape;
		return h;
	}

	static Numpty<T> fill(int aLen, T aValue) {
		Numpty<T> h;
		h.resize(aLen);
		std::fill(h.begin(), h.end(), aValue);
		h.set_shape(aLen);
		return h;
	}

	static Numpty<T> zeros(int aLen) {
		return fill(aLen, 0);
	}


	void removeFirstRow() {
        assert(this->shape.size() == 1);
		this->erase(this->begin());
		this->shape[0]--;
	}

	void removeFirstRow2d() {
		assert(this->shape.size() == 2);
		int numberOfRows = this->shape[0];
		int rowLength = this->shape[1];
		T* front = (T*)this->data();
		T* secondRow = front + rowLength;
		int elementsToMove = --numberOfRows * rowLength;
		std::memmove(front, secondRow, elementsToMove * sizeof(T));
		this->resize(elementsToMove);
		this->shape[0] = numberOfRows;
	}

	void removeFirstRow3d() {
		assert(this->shape.size() == 3);
		T* front = (T*)this->data();
		int elementsToMove = this->shape[1] * this->shape[2];
		T* secondRow = front + elementsToMove;
		std::memmove(front, secondRow, elementsToMove * sizeof(T));
		this->resize(elementsToMove);
		this->shape[0]--;
	}

	void removeAllButLastRow() {
		while (this->shape[0] > 1) {
			if (shape.size() == 2)
				this->removeFirstRow2d();
			else if (shape.size() == 2)
				this->removeFirstRow3d();
			else
				this->removeFirstRow();
		}
	}

	const T& operator [](int idx) const {
		if (idx < 0)
			return this->at(this->size() + idx);
		return this->at(idx);
	}

	T& operator [](int idx) {
		if (idx < 0)
			return this->at(this->size() + idx);
		return this->at(idx);
	}

	void copy(const Numpty<T>& aOther) {
		this->resize(aOther.size());
		memcpy(this->data(), aOther.data(), aOther.size() * sizeof(T));
		this->shape = aOther.shape;
	}

#ifdef NOT_NEEDED

	static void operation1(const Numpty<T>& aSrc, Numpty<T>& aDest) {
		// perform [:,-1] on a 3d array of shape (aa,bb,cc)
		// ie remove bb
		// and take only cc-1
		int aa = aSrc.shape[0];
		int bb = aSrc.shape[1];
		int cc = aSrc.shape[2];

		aDest = Numpty<T>::zeros(aa * cc);
		aDest.set_shape(aa, cc);

		T* dst = aDest.data();
		for (int a = 0; a < aa; a++) {
			int index = a * (bb * cc) + (bb - 1) * cc;
			T* src = (T*)aSrc.data() + index;
			memcpy(dst, src, cc * sizeof(T));
			dst += cc;
		}
	}

	static void test_operation1() {
	
	
		Numpty<float> s = Numpty<float>::zeros(24);
		for (int i = 0; i < 24; i++)
			s[i] = i;

		s.set_shape(2, 3, 4);

		Numpty<float> d;
		Numpty::operation1(s, d);
	//	assert(d == {8, 9, 10, 11, 20, 21, 22, 23});
	}
#endif

};



