"""The state of the rules, as src/rules/rules.h has it."""
import ctypes as C
import os
import re

TOP = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
_text = re.sub(r'/\*.*?\*/', '', open(os.path.join(TOP, 'src', 'rules', 'rules.h')).read(), flags=re.S)
_sizes = {n: int(v) for n, v in re.findall(r'#define (\w+) (\d+)\s*$', _text, re.M)}


def _struct(name, types):
    body = re.search(r'typedef struct \{([^{}]*)\} %s;' % name, _text).group(1)
    fields = []
    for kind, names in re.findall(r'(\w+)\s+([^;]+);', body):
        for n in names.split(','):
            m = re.match(r'\s*(\w+)(?:\[(\w+)\])?\s*$', n)
            t = types[kind]
            if m.group(2):
                t = t * int(_sizes.get(m.group(2), m.group(2)))
            fields.append((m.group(1), t))
    return type(name, (C.LittleEndianStructure,), {'_pack_': 1, '_layout_': 'ms', '_fields_': fields})


_types = {'uint8_t': C.c_uint8, 'uint16_t': C.c_uint16}
Thing = _struct('thing_t', _types)
State = _struct('state_t', dict(_types, thing_t=Thing))
