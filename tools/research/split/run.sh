set -e
cd /c/Users/user/Projects/burnout3recomp
python build/agent_split/features.py
python build/agent_split/evidence.py > build/agent_split/evidence.txt
python build/agent_split/affinity.py
python build/agent_split/split.py
python build/agent_split/emit.py
