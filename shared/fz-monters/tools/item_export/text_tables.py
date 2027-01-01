"""Index aligned text-pointer arrays in the PAC by their parent header field."""
from struct import unpack_from
import re


def index_text_tables(pac,dest,table,dump):
    # Values at consecutive aligned words that point to CP932 character
    # boundaries. A numeric value can also point to text by chance. Require
    # two or more adjacent references and a non-empty start-of-string match.
    starts = set()
    valid = set()
    pool = pac.data[pac.head:pac.pool_end]
    for m in re.finditer(rb"[^\0]+\0", pool):
        p = pac.head+m.start()
        starts.add(p)
        for ch in m[0][:-1].decode("cp932"):
            valid.add(p)
            p += len(ch.encode("cp932"))
        if p != pac.head+m.end()-1:
            raise ValueError("invalid text boundary")

    rows = []
    blocks = []
    for a,b in pac.section_end.items():
        fields = [f"0x{k:04x}" for k,p in pac.fields.items() if p==a]
        run = []
        for addr in range(a,b+4,4):
            val = unpack_from("<I",pac.data,addr)[0] if addr+4<=b else 0
            if val in valid:
                run.append((addr,val))
                continue
            if len(run)>=2 and any(p in starts for _,p in run):
                block = dict(header=" ".join(fields),section=a,table=run[0][0],count=len(run))
                blocks.append(block)
                for i,(pos,p) in enumerate(run):
                    rows.append(dict(**block,index=i,word=pos,offset=p,substring=p not in starts,
                                     text=pac.string(p)))
            run.clear()
    table(dest/"mhfpac_pointer_runs.csv",rows)
    dump(dest/"mhfpac_pointer_index.json",blocks)
    return dict(candidate_runs=len(blocks),references=len(rows),
                distinct_addresses=len({r["offset"] for r in rows}))
