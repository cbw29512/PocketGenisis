"""Actual C++ controlled unified writer and independent career/resource replay."""
import sys
from pathlib import Path
from audit_personality_prefix import meta
from observatory_segment_prefix import committed_prefix
from audit_prospecting import audit
from audit_career_time import audit as career_audit


def main(root):
    info, segments=committed_prefix(root,3)
    result=audit(segments,info)
    assert result==dict(paid_surveys=3,completed_tiles=1,partly_surveyed=0,paid_mining_actions=0,extracted_ore_units=0,stockpile_work=0,manually_transferred_ore=0)
    career=career_audit(root,3)
    assert career['checkpoint_tick']==3
    # Three durable real paid actions for the new role, not three invented
    # calendar events or a discoverable catalog entry.
    actual=(root/'segments/1-3.segment/seed-47.prospecting.csv')
    prior=actual.read_text();lines=prior.splitlines()
    # Corrupt a terminal reveal and require independent physical rejection.
    fields=lines[-1].split(',');fields[5]='0';lines[-1]=','.join(fields)
    actual.write_text('\n'.join(lines)+'\n')
    try:
        try:audit(segments,info)
        except ValueError:pass
        else:raise AssertionError('forged mineral result accepted')
    finally:actual.write_text(prior)
    print('PASS independent real prospecting state, paid career reconciliation and false discovery refusal')


if __name__=='__main__':main(Path(sys.argv[1]))
