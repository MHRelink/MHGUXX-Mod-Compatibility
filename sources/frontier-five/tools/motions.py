"""Local LMT67 comparison for the private GU weapon animations.

Only offsets are relocated. Track samples, bounds, events and clip headers
are compared as data. No compatibility registry or external API is needed.
"""
import struct
from .controllers import require,word

HEADER = struct.Struct('<4sHH')
POINTER = struct.Struct('<I')
CLIP = 64
TRACK = 36
EVENT_GROUP = 72


class Motions:
    def __init__(self, source):
        magic, version, n = HEADER.unpack_from(source)
        require((magic, version, n) == (b'LMT\0', 67, 256), 'Expected GU LMT67 with 256 slots')
        self.source = source
        self.offset = HEADER.size + 4*n
        self.slots = struct.unpack_from('<256I', source, HEADER.size)

    def _layout(self, slot):
        root = self.slots[slot]
        blocks = {}
        pointers = {}

        def span(position, length):
            require(self.offset <= position <= len(self.source) - length,
                    f'Clip {slot}, block {position} + {length} outside LMT')
            require(blocks.setdefault(position, length) == length, 'Incompatible references to one span')

        def reference(field, length, required=False):
            target = word(self.source, field)
            if target:
                span(target, length)
                pointers[field] = target
            else:
                require(not required, f'Missing clip {slot} field {field}')
            return target

        span(root, CLIP)
        n = word(self.source, root+4)
        require(0 < n < 4096, 'Invalid track count')
        tracks = reference(root, n*TRACK, True)
        for track in range(tracks, tracks+n*TRACK, TRACK):
            width = word(self.source, track+8)
            reference(track+12, width, bool(width))
            reference(track+32, 32)
        events = reference(root+52, 4*EVENT_GROUP)
        if events:
            for i in range(4):
                last = events + (i+1)*EVENT_GROUP
                entries = word(self.source, last-8)
                if entries:
                    reference(last-4, 8*entries, True)
        return blocks, pointers

    def emit(self, slot, output):
        blocks, pointers = self._layout(slot)
        # Copy each referenced span once, then update only the offset words.
        locations = {}
        updates = {}
        for original, length in sorted(blocks.items()):
            output.extend(bytes((-len(output)) & 15))
            new = len(output)
            locations[original] = new
            output.extend(self.source[original:original+length])
            for pos, target in pointers.items():
                if original <= pos < original+length:
                    require(pos+4 <= original+length, 'Truncated pointer')
                    updates[new+(pos-original)] = target
        require(len(updates) == len(pointers), 'Pointer without a unique owning block')
        for pos, target in updates.items():
            POINTER.pack_into(output, pos, locations[target])
        return locations[self.slots[slot]]

    def clip(self, slot):
        # An offset of zero is reserved for an absent resource.
        normalized = bytearray(16)
        header = self.emit(slot, normalized)
        return header, normalized


def selected_bank(source, slots):
    """Keep only explicit private slots, never alias optional retail variants."""
    original = Motions(source)
    body = bytearray(original.offset)
    body[:HEADER.size] = source[:HEADER.size]
    for slot in sorted(slots):
        require(0 <= slot < 128 and original.slots[slot], f"Missing source slot {slot}")
        POINTER.pack_into(body, HEADER.size + slot * 4, original.emit(slot, body))
    body.extend(bytes((-len(body)) & 15))
    moved = Motions(body)
    require({i for i, path in enumerate(moved.slots) if path} == set(slots), "Unexpected slots")
    for slot in slots:
        require(moved.clip(slot) == original.clip(slot), f"Changed clip {slot}")
    return bytes(body)


def private_bank(base, expanded):
    original = Motions(base)
    combined = Motions(expanded)
    body = bytearray(combined.offset)
    body[:HEADER.size] = expanded[:HEADER.size]
    owned = []
    for i, off in enumerate(combined.slots):
        if original.slots[i]:
            require(off and original.clip(i) == combined.clip(i), f'Changed stock W02 animation {i}')
        elif off:
            owned.append(i)
            POINTER.pack_into(body, HEADER.size + i*4, combined.emit(i, body))
    body.extend(bytes((-len(body)) & 15))
    moved = Motions(body)
    require(all(moved.clip(i) == combined.clip(i) for i in owned), 'W02 animation relocation failed')
    return bytes(body), owned
