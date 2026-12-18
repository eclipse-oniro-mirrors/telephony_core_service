/*
 * Copyright (C) 2026 Huawei Device Co., Ltd.
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
 
#ifndef NTN_PARAMETER_STUB_H
#define NTN_PARAMETER_STUB_H

#include <dlfcn.h>

#include <string>
#include <unordered_map>

#include "stub.h"

namespace OHOS {
namespace Telephony {
inline constexpr const char *GET_PARAMETER_SYMBOL =
    "_ZN4OHOS6system12GetParameterERKNSt3__h12basic_stringIcNS1_11char_traitsIcEENS1_9allocatorIcEEEES9_";

inline std::unordered_map<std::string, std::string> &NtnParamMap()
{
    static std::unordered_map<std::string, std::string> parameterMap;
    return parameterMap;
}

inline std::string GetParameterStub(const std::string &key, const std::string &def)
{
    auto it = NtnParamMap().find(key);
    return it != NtnParamMap().end() ? it->second : def;
}

class NtnParameterStub {
public:
    NtnParameterStub()
    {
        NtnParamMap().clear();
        using GetParameterFunc = std::string (*)(const std::string &, const std::string &);
        auto real = reinterpret_cast<GetParameterFunc>(dlsym(RTLD_DEFAULT, GET_PARAMETER_SYMBOL));
        if (real == nullptr) {
            return;
        }
        stub_.Set(real, GetParameterStub);
        valid_ = true;
    }

    ~NtnParameterStub()
    {
        stub_.Clear();
        NtnParamMap().clear();
    }

    bool IsValid() const
    {
        return valid_;
    }

    void Set(const std::string &key, const std::string &value)
    {
        NtnParamMap()[key] = value;
    }

    void Clear()
    {
        NtnParamMap().clear();
    }

private:
    Stub stub_;
    bool valid_ = false;
};
} // namespace Telephony
} // namespace OHOS

#endif // NTN_PARAMETER_STUB_H
