/*
 * Copyright (C) 2015 Fanout, Inc.
 * Copyright (C) 2025 Fastly, Inc.
 *
 * This file is part of Pushpin.
 *
 * $FANOUT_BEGIN_LICENSE:APACHE2$
 *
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
 *
 * $FANOUT_END_LICENSE$
 */

#ifndef DEFERRED_H
#define DEFERRED_H

#include "defercall.h"
#include <any>
#include <boost/signals2.hpp>
#include <utility>

class DeferredResult {
public:
    bool success;
    std::any value;

    DeferredResult() : success(false) {}

    DeferredResult(bool _success, std::any _value = {})
        : success(_success), value(std::move(_value)) {}

    template <typename T> T get() const {
        if (auto *p = std::any_cast<T>(&value))
            return *p;
        return T{};
    }
};

class Deferred {
public:
    virtual ~Deferred();

    boost::signals2::signal<void(const DeferredResult &)> finished;

protected:
    Deferred();

    void setFinished(bool ok, std::any value = {});

private:
    DeferredResult result_;
    DeferCall deferCall_;

    void doFinish();
};

#endif
