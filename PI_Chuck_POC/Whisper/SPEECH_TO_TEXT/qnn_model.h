#pragma once

#include <string>

#include "dam_defs.h"

using namespace std;

#include "model_type.h"
#include "qnn/QnnInstance.h"

class QnnModel {
public:

    QnnModel(MODEL_SIZE aSize, MODEL_TYPE aType, MODEL_CHIP aChip = CPU, const std::string& aLan = "en");

    virtual ~QnnModel();

protected:

public:
    virtual bool run() {
        return mQnn->run();
    }

    virtual void clear_tensors() {}

    template<class T>
    bool present_ip_tensor(const vector<T>& aSrc, const vector<int>& aShape, int aTensorIndex){
        return mQnn->present_ip_tensor((void*)aSrc.data(), aSrc.size() * sizeof(T), aTensorIndex);
    }

    template<class T>
    bool copy_op_tensor(Numpty<T>& aDst, int aTensorIndex) {
        aDst.set_shape(get_output_shape(aTensorIndex));
#ifndef DEC_QNN
//all o/ps are floats

        std::vector<_Float16> f16;

        int size = mQnn->get_output_tensor_size_bytes(aTensorIndex) / sizeof(_Float16);
        f16.resize(size);

        if (mQnn->copy_op_tensor(f16.data(), aTensorIndex)) {
            aDst.resize(size);
            for (int i = 0; i < size; i++)
                aDst[i] = f16[i];

            return true;
        }
#else
        int size = mQnn->get_output_tensor_size_bytes(aTensorIndex) / sizeof(T);
        aDst.resize(size);
        return mQnn->copy_op_tensor(aDst.data(), aTensorIndex);
#endif
      return false;
    }

    void push_input_shape(std::vector<int> aShape) {input_shapes_.push_back(aShape);}
    void push_output_shape(std::vector<int> aShape) {output_shapes_.push_back(aShape);}

    std::vector<int> get_input_shape(int aIndex) {
        return input_shapes_[aIndex];
    }

    std::vector<int> get_output_shape(int aIndex) {
        return output_shapes_[aIndex];
    }

private:
    std::vector<std::vector<int>> input_shapes_;
    std::vector<std::vector<int>> output_shapes_;

    QnnInstance* mQnn;
};

