/*
 * Copyright (C) 2026 Fastly, Inc.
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

#include "domainmap.h"
#include "test.h"
#include <algorithm>

static QByteArray match(const QStringList &routes, bool ssl, const QByteArray &path) {
    DomainMap map;
    for (const QString &line : routes)
        TEST_ASSERT(map.addRouteLine(line));

    return map.entry(DomainMap::Http, ssl, "example.com", path).id;
}

static void specificity() {
    // Longest path wins, regardless of order
    QStringList routes = {"*,id=root a:80", "*,path_beg=/a,id=short a:80",
                          "*,path_beg=/a/b,id=long a:80"};
    TEST_ASSERT_EQ(match(routes, false, "/a/b/c"), QByteArray("long"));
    std::reverse(routes.begin(), routes.end());
    TEST_ASSERT_EQ(match(routes, false, "/a/b/c"), QByteArray("long"));

    // The ssl condition does not take priority over a longer path, regardless of order
    routes = {"*,path_beg=/a/b,id=long a:80", "*,ssl=yes,path_beg=/a,id=ssl a:80"};
    TEST_ASSERT_EQ(match(routes, true, "/a/b/c"), QByteArray("long"));
    std::reverse(routes.begin(), routes.end());
    TEST_ASSERT_EQ(match(routes, true, "/a/b/c"), QByteArray("long"));

    // The ssl condition breaks ties for the same path, regardless of order
    routes = {"*,path_beg=/a,id=any a:80", "*,ssl=yes,path_beg=/a,id=ssl a:80"};
    TEST_ASSERT_EQ(match(routes, true, "/a/b/c"), QByteArray("ssl"));
    TEST_ASSERT_EQ(match(routes, false, "/a/b/c"), QByteArray("any"));
    std::reverse(routes.begin(), routes.end());
    TEST_ASSERT_EQ(match(routes, true, "/a/b/c"), QByteArray("ssl"));
    TEST_ASSERT_EQ(match(routes, false, "/a/b/c"), QByteArray("any"));
}

extern "C" int domainmap_test(ffi::TestException *out_ex) {
    TEST_CATCH(specificity());

    return 0;
}
