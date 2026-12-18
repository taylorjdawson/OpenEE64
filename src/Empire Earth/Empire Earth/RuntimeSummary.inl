// Included inside EETrace. The drain thread alone owns this state. Only counts,
// coverage flags and digests leave the worker, never the transient event records.
constexpr uint32_t SummaryMagic = 0x31534545; // EES1
constexpr unsigned BlockSteps = 1024, SummaryLimit = 16 * 1024 * 1024;
constexpr Kind Stats = Kind(19), Fingerprint = Kind(20), Seal = Kind(21);
static_assert(2 + (SummaryLimit / BlockSteps + 1) * 2 + 2 <= Limit);

struct Summary {
    enum Flag : uint32_t { Invalid = 1, Disagreement = 2, ReplyOverflow = 4 };
    enum Field { Steps, Batches, Requests, Broadcasts, Saves, Loads, Disconnects, Timeouts, Pauses, Events };

    // A host can receive either response first. Join by CT, independently
    // of block boundaries. A full pending set invalidates the comparison.
    struct Replies {
        bool used = false, local = false;
        uint32_t ct = 0, value = 0, count = 0, slots[2] = {};
    } pending[256];
    uint32_t localSlot = UINT32_MAX, remoteSlot = UINT32_MAX, responses = 0;
    uint32_t flags = 0, sequence = 2, nextPT, nextCT, remaining = 0, commands = 0, ordinal = 0;
    uint32_t connects = 0, disconnects = 0;
    bool inside = false, requested = false, sampled = false, haveBatch = false;
    Kind operation = Header;
    Record header, stats{};
    CC_SHA256_CTX hash, coverage;

    explicit Summary(const Record* start) : nextPT(start[0].pt), nextCT(start[1].data[0]), header(start[0])
    {
        constexpr char domain[] = "OpenEE64/EES1/coverage";
        CC_SHA256_Init(&coverage);
        CC_SHA256_Update(&coverage, domain, sizeof(domain) - 1);
        CC_SHA256_Update(&coverage, header.data + 2, 32);
        begin();
    }

    void begin()
    {
        stats = {sequence, SummaryMagic, Stats, nextPT, {}, 0};
        CC_SHA256_Init(&hash);
        constexpr char domain[] = "OpenEE64/EES1/block";
        CC_SHA256_Update(&hash, domain, sizeof(domain) - 1);
        CC_SHA256_Update(&hash, header.data + 2, 32);
        CC_SHA256_Update(&hash, &nextPT, sizeof(nextPT));
    }

    void require(bool ok)
    {
        if (!ok)
            flags |= Invalid;
    }

    void checksum(const Record& event)
    {
        uint32_t ct = event.data[0], value = event.data[1], slot = event.data[2];
        require(slot < 255);
        if (event.kind == LocalChecksum) {
            if (localSlot == UINT32_MAX)
                localSlot = slot;
            require(localSlot == slot);
        } else {
            ++responses;
            require(header.data[1] == 1);
        }
        if (header.data[1] != 1)
            return;
        Replies* row = nullptr;
        for (auto& candidate : pending) {
            if (candidate.used && candidate.ct == ct) {
                row = &candidate;
                break;
            }
            if (!row && !candidate.used)
                row = &candidate;
        }
        if (!row) {
            flags |= ReplyOverflow;
            return;
        }
        if (!row->used) {
            row->used = true;
            row->ct = ct;
            row->value = value;
        }
        if (row->value != value)
            flags |= Disagreement;
        if (event.kind == LocalChecksum) {
            require(!row->local);
            row->local = true;
        } else if (row->count < 2) {
            row->slots[row->count++] = slot;
        } else {
            flags |= Invalid;
        }
        if (row->local && row->count == 2) {
            bool first = row->slots[0] == localSlot;
            require(first != (row->slots[1] == localSlot));
            uint32_t other = row->slots[first ? 1 : 0];
            if (remoteSlot == UINT32_MAX)
                remoteSlot = other;
            require(other == remoteSlot);
            *row = {};
        }
    }

    void consume(const Record& r)
    {
        auto* counts = stats.data;
        ++counts[Events];
        uint32_t a = r.data[0], b = r.data[1], c = r.data[2];
        // Fixed 20-byte canonical frame. Discard local queue depth, targeted
        // traffic, transport order, peer slots on checksums and wall time.
        uint32_t frame[] = {r.kind, r.pt, a, b, c};
        switch (r.kind) {
        case Batch:
            if (!haveBatch && header.pt == UINT32_MAX) {
                stats.pt = nextPT = r.pt;
                nextCT = a;
            }
            require(a == nextCT && r.pt == nextPT && !inside && !remaining && !commands
                    && requested == sampled && b <= 1);
            // Equal sample counts can hide different requested CTs or PT mappings.
            CC_SHA256_Update(&coverage, frame, sizeof(frame));
            ++nextCT;
            ++counts[Batches];
            haveBatch = true;
            requested = b != 0;
            sampled = false;
            remaining = c;
            commands = r.data[3];
            break;
        case LocalChecksum:
            require(haveBatch && a == nextCT - 1 && requested && !sampled && r.pt == nextPT && !inside);
            sampled = true;
            ++counts[Requests];
            checksum(r);
            frame[4] = 0;
            break;
        case PeerChecksum:
            checksum(r);
            return;
        case Input:
            require(commands && !inside && r.pt == nextPT && requested == sampled);
            if (commands)
                --commands;
            if (a == 256 && !b && !c)
                return;
            ++ordinal;
            require(a < 256 && b < 256 && c == ordinal);
            ++counts[Broadcasts];
            break;
        case Before:
            require(!inside && r.pt == nextPT && remaining && !commands && requested == sampled && c == ordinal);
            if (remaining)
                --remaining;
            ordinal = 0;
            inside = true;
            break;
        case After:
            require(inside && r.pt == nextPT + 1 && !c);
            ++nextPT;
            ++counts[Steps];
            inside = false;
            break;
        case SaveBegin: case LoadBegin:
            require(operation == Header);
            operation = r.kind;
            break;
        case SaveEnd: case LoadEnd:
            require(operation == (r.kind == SaveEnd ? SaveBegin : LoadBegin));
            operation = Header;
            ++counts[r.kind == SaveEnd ? Saves : Loads];
            break;
        case Connect: ++connects; return;
        case Disconnect: ++disconnects; ++counts[Disconnects]; return;
        case ConnectResult:
            require(connects != 0);
            if (connects)
                --connects;
            return;
        case DisconnectResult:
            require(disconnects != 0);
            if (disconnects)
                --disconnects;
            return;
        case WaitTimeout: ++counts[Timeouts]; return;
        case NoProgress: ++counts[Pauses]; return;
        default: flags |= Invalid; return;
        }
        CC_SHA256_Update(&hash, frame, sizeof(frame));
    }

    bool flush(int fd, uint64_t lost)
    {
        Record pair[] = {stats, {sequence + 1, SummaryMagic, Fingerprint, stats.pt,
                                 {flags, lost > UINT32_MAX ? UINT32_MAX : uint32_t(lost)}, 0}};
        CC_SHA256_Final(reinterpret_cast<unsigned char*>(pair[1].data + 2), &hash);
        if (!persist(fd, pair, 2))
            return false;
        sequence += 2;
        begin();
        return true;
    }

    bool finish(int fd, uint64_t lost, Record& footer)
    {
        require(!inside && !remaining && !commands && !ordinal && requested == sampled
                && !connects && !disconnects && operation == Header && localSlot != UINT32_MAX);
        for (auto& row : pending)
            require(!row.used);
        // Always commit a terminal block (possibly zero steps) for late
        // replies, operations or observer events after the last full block.
        if (!flush(fd, lost))
            return false;
        Record seal = {sequence++, SummaryMagic, Seal, nextPT, {responses, flags}, 0};
        uint32_t slot = header.data[1] == 1 ? remoteSlot : localSlot;
        CC_SHA256_Update(&coverage, &slot, sizeof(slot));
        CC_SHA256_Final(reinterpret_cast<unsigned char*>(seal.data + 2), &coverage);
        footer.magic = SummaryMagic;
        footer.sequence = sequence;
        status("Trace summary blocks=%u events=%llu flags=%u\n",
                (sequence - 3) / 2, (unsigned long long)(footer.data[0] + (uint64_t(footer.data[1]) << 32)), flags);
        return persist(fd, &seal, 1);
    }
};
