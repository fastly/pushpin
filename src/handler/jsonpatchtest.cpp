/*
 * Copyright (C) 2015 Fanout, Inc.
 * Copyright (C) 2024-2025 Fastly, Inc.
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

#include "jsonpatch.h"
#include "qtcompat.h"
#include "test.h"
#include "variant.h"

static void patch() {
    VariantMap data;
    data["foo"] = "bar";

    VariantMap op;
    op["op"] = "test";
    op["path"] = "/foo";
    op["value"] = "bar";
    QString msg;
    Variant ret = JsonPatch::patch(data, VariantList() << op, &msg);
    TEST_ASSERT(ret.isValid());
    data = ret.toMap();

    op.clear();
    op["op"] = "add";
    op["path"] = "/fruit";
    op["value"] = VariantList() << "apple";
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    data = ret.toMap();
    TEST_ASSERT_EQ(typeId(data["fruit"]), VariantType::List);
    TEST_ASSERT_EQ(data["fruit"].toList()[0].toString(), QString("apple"));

    op.clear();
    op["op"] = "copy";
    op["from"] = "/foo";
    op["path"] = "/fruit/-";
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    data = ret.toMap();
    TEST_ASSERT_EQ(data["fruit"].toList()[1].toString(), QString("bar"));

    op.clear();
    op["op"] = "replace";
    op["path"] = "/fruit/1";
    VariantMap bowl;
    bowl["cherries"] = true;
    bowl["grapes"] = 5;
    op["value"] = bowl;
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    data = ret.toMap();
    TEST_ASSERT_EQ(typeId(data["fruit"].toList()[1]), VariantType::Map);
    TEST_ASSERT_EQ(data["fruit"].toList()[1].toMap().value("cherries").toBool(), true);
    TEST_ASSERT_EQ(data["fruit"].toList()[1].toMap().value("grapes").toInt(), 5);

    op.clear();
    op["op"] = "remove";
    op["path"] = "/fruit/1/cherries";
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    data = ret.toMap();
    TEST_ASSERT(!data["fruit"].toList()[1].toMap().contains("cherries"));
    TEST_ASSERT_EQ(data["fruit"].toList()[1].toMap().value("grapes").toInt(), 5);

    op.clear();
    op["op"] = "move";
    op["from"] = "/fruit/0";
    op["path"] = "/foo";
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    data = ret.toMap();
    TEST_ASSERT_EQ(data["foo"].toString(), QString("apple"));
    TEST_ASSERT_EQ(data["fruit"].toList()[0].toMap().value("grapes").toInt(), 5);
}

static Variant applyOne(const Variant &data, const QString &op, const QString &path,
                        const Variant &value) {
    VariantMap m;
    m["op"] = op;
    m["path"] = path;
    m["value"] = value;
    return JsonPatch::patch(data, VariantList() << m);
}

static void addToArray() {
    VariantMap data;
    data["a"] = VariantList() << "x" << "z";

    // Insert before existing element
    Variant ret = applyOne(data, "add", "/a/1", "y");
    TEST_ASSERT(ret.isValid());
    TEST_ASSERT(ret.toMap()["a"].toList() == (VariantList() << "x" << "y" << "z"));

    // Index equal to the length means append
    ret = applyOne(data, "add", "/a/2", "y");
    TEST_ASSERT(ret.isValid());
    TEST_ASSERT(ret.toMap()["a"].toList() == (VariantList() << "x" << "z" << "y"));

    // Index past the end is an error
    ret = applyOne(data, "add", "/a/3", "y");
    TEST_ASSERT(!ret.isValid());

    // Other ops need an existing element
    ret = applyOne(data, "replace", "/a/2", "y");
    TEST_ASSERT(!ret.isValid());
    ret = applyOne(data, "remove", "/a/2", Variant());
    TEST_ASSERT(!ret.isValid());
    ret = applyOne(data, "test", "/a/2", Variant());
    TEST_ASSERT(!ret.isValid());

    // Move and copy insert too
    VariantMap op;
    op["op"] = "move";
    op["from"] = "/a/1";
    op["path"] = "/a/0";
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    TEST_ASSERT(ret.toMap()["a"].toList() == (VariantList() << "z" << "x"));

    op["op"] = "copy";
    ret = JsonPatch::patch(data, VariantList() << op);
    TEST_ASSERT(ret.isValid());
    TEST_ASSERT(ret.toMap()["a"].toList() == (VariantList() << "z" << "x" << "z"));
}

static void testValues() {
    VariantMap data;
    data["i"] = 1;
    data["d"] = 1.5;
    data["s"] = "1";
    data["b"] = true;

    TEST_ASSERT(applyOne(data, "test", "/i", 1).isValid());
    TEST_ASSERT(applyOne(data, "test", "/i", 1.0).isValid());
    TEST_ASSERT(applyOne(data, "test", "/d", 1.5).isValid());

    // Different numbers
    TEST_ASSERT(!applyOne(data, "test", "/d", 1.6).isValid());
    TEST_ASSERT(!applyOne(data, "test", "/d", 2).isValid());

    // Different types
    TEST_ASSERT(!applyOne(data, "test", "/s", 1).isValid());
    TEST_ASSERT(!applyOne(data, "test", "/b", 1).isValid());

    // Missing
    TEST_ASSERT(!applyOne(data, "test", "/missing", Variant()).isValid());
}

extern "C" int jsonpatch_test(ffi::TestException *out_ex) {
    TEST_CATCH(patch());
    TEST_CATCH(addToArray());
    TEST_CATCH(testValues());

    return 0;
}
