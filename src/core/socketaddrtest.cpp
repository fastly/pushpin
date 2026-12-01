/*
 * Copyright (C) 2026 Fastly, Inc.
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
 */

#include "socketaddr.h"
#include "test.h"

static void null_addr() {
    SocketAddr a;
    TEST_ASSERT(a.isNull());
    TEST_ASSERT_EQ(a.port(), (uint16_t)0);
    TEST_ASSERT_EQ(a.scopeId(), (uint32_t)0);
    TEST_ASSERT(a.toString().isEmpty());

    // Constructing with a null IpAddr must normalize port and scopeId to 0.
    SocketAddr b(IpAddr(), 80, 2);
    TEST_ASSERT(b.isNull());
    TEST_ASSERT_EQ(b.port(), (uint16_t)0);
    TEST_ASSERT_EQ(b.scopeId(), (uint32_t)0);
    TEST_ASSERT(b.toString().isEmpty());
}

static void ipv4() {
    SocketAddr a(IpAddr("1.2.3.4"), 80);
    TEST_ASSERT(!a.isNull());
    TEST_ASSERT(a.isIpv4());
    TEST_ASSERT(!a.isIpv6());
    TEST_ASSERT_EQ(a.addr(), IpAddr("1.2.3.4"));
    TEST_ASSERT_EQ(a.port(), (uint16_t)80);
    TEST_ASSERT_EQ(a.scopeId(), (uint32_t)0);
    TEST_ASSERT_EQ(a.toString(), QString("1.2.3.4:80"));
}

static void ipv6() {
    SocketAddr a(IpAddr("::1"), 443);
    TEST_ASSERT(!a.isNull());
    TEST_ASSERT(!a.isIpv4());
    TEST_ASSERT(a.isIpv6());
    TEST_ASSERT_EQ(a.addr(), IpAddr("::1"));
    TEST_ASSERT_EQ(a.port(), (uint16_t)443);
    TEST_ASSERT_EQ(a.scopeId(), (uint32_t)0);
    TEST_ASSERT_EQ(a.toString(), QString("[::1]:443"));
}

static void ipv6_with_scope() {
    SocketAddr a(IpAddr("fe80::1"), 80, 2);
    TEST_ASSERT(!a.isNull());
    TEST_ASSERT(a.isIpv6());
    TEST_ASSERT_EQ(a.addr(), IpAddr("fe80::1"));
    TEST_ASSERT_EQ(a.port(), (uint16_t)80);
    TEST_ASSERT_EQ(a.scopeId(), (uint32_t)2);
    TEST_ASSERT_EQ(a.toString(), QString("[fe80::1%2]:80"));
}

static void scope_stripped_from_addr() {
    // Scope passed via QHostAddress string notation should be stripped from
    // addr() and represented only via scopeId().
    IpAddr qaddr;
    qaddr.setAddress("fe80::1");
    qaddr.setScopeId("3");
    SocketAddr a(qaddr, 80, 3);
    TEST_ASSERT_EQ(a.addr(), IpAddr("fe80::1"));
    TEST_ASSERT_EQ(a.scopeId(), (uint32_t)3);
    // addr() must not carry a scope
    TEST_ASSERT(a.addr().scopeId().isEmpty());
}

static void scope_normalized_for_non_ipv6() {
    // scopeId must be normalized to 0 for non-IPv6 addresses so that toString()
    // and operator== remain consistent.
    SocketAddr a(IpAddr("1.2.3.4"), 80, 5);
    TEST_ASSERT_EQ(a.scopeId(), (uint32_t)0);
    TEST_ASSERT_EQ(a.toString(), QString("1.2.3.4:80"));
    TEST_ASSERT(a == SocketAddr(IpAddr("1.2.3.4"), 80));
}

static void equality() {
    SocketAddr a(IpAddr("1.2.3.4"), 80);
    SocketAddr b(IpAddr("1.2.3.4"), 80);
    SocketAddr c(IpAddr("1.2.3.4"), 81);
    SocketAddr d(IpAddr("fe80::1"), 80, 2);
    SocketAddr e(IpAddr("fe80::1"), 80, 3);
    SocketAddr f(IpAddr("fe80::1"), 80, 2);

    TEST_ASSERT(a == b);
    TEST_ASSERT(!(a == c));
    TEST_ASSERT(!(d == e));
    TEST_ASSERT(d == f);
}

extern "C" int socketaddr_test(ffi::TestException *out_ex) {
    TEST_CATCH(null_addr());
    TEST_CATCH(ipv4());
    TEST_CATCH(ipv6());
    TEST_CATCH(ipv6_with_scope());
    TEST_CATCH(scope_stripped_from_addr());
    TEST_CATCH(scope_normalized_for_non_ipv6());
    TEST_CATCH(equality());

    return 0;
}
