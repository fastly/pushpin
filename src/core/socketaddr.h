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

#ifndef SOCKETADDR_H
#define SOCKETADDR_H

#include "ipaddr.h"
#include <QAbstractSocket>
#include <QString>
#include <cstdint>

// Mirrors std::net::SocketAddr from Rust. Holds an IP address, port, and
// optional IPv6 scope ID (as a numeric interface index, mirroring the u32 in
// std::net::SocketAddrV6). The scope is stored separately from the address.
class SocketAddr {
public:
    // Constructs a null SocketAddr.
    SocketAddr() : port_(0), scopeId_(0) {}

    // Constructs a SocketAddr from an IP address, port, and optional scope ID.
    // If addr is null, port and scopeId are forced to 0.
    // scopeId is ignored (normalized to 0) for non-IPv6 addresses.
    SocketAddr(const IpAddr &addr, uint16_t port, uint32_t scopeId = 0) {
        addr_ = addr;
        if (addr_.isNull()) {
            port_ = 0;
            scopeId_ = 0;
        } else if (addr_.protocol() == QAbstractSocket::IPv6Protocol) {
            addr_.setScopeId(QString());
            port_ = port;
            scopeId_ = scopeId;
        } else {
            port_ = port;
            scopeId_ = 0;
        }
    }

    bool isNull() const { return addr_.isNull(); }
    bool isIpv4() const { return addr_.protocol() == QAbstractSocket::IPv4Protocol; }
    bool isIpv6() const { return addr_.protocol() == QAbstractSocket::IPv6Protocol; }

    // Returns the IP address without scope ID.
    IpAddr addr() const { return addr_; }

    uint16_t port() const { return port_; }

    // Returns the IPv6 scope ID as a numeric interface index, or 0 if not set.
    uint32_t scopeId() const { return scopeId_; }

    // Returns a string such as "1.2.3.4:80", "[::1]:80", or "[fe80::1%2]:80".
    // Returns an empty string for a null SocketAddr.
    QString toString() const {
        if (isNull())
            return QString();
        if (isIpv6()) {
            QString s = "[" + addr_.toString();
            if (scopeId_ != 0)
                s += "%" + QString::number(scopeId_);
            s += "]:" + QString::number(port_);
            return s;
        }
        return addr_.toString() + ":" + QString::number(port_);
    }

    bool operator==(const SocketAddr &other) const {
        return addr_ == other.addr_ && port_ == other.port_ && scopeId_ == other.scopeId_;
    }
    bool operator!=(const SocketAddr &other) const { return !(*this == other); }

private:
    IpAddr addr_;
    uint16_t port_;
    uint32_t scopeId_;
};

#endif // SOCKETADDR_H
