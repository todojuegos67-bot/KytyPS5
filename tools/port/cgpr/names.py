import re,sys,os
sys.path.insert(0,os.path.dirname(__file__))
def f1(s):
    v=0x811c9dc5
    for ch in s.encode('latin1'): v=((ch^v)*0x1000193)&0xffffffff
    return v
def build():
    m={}
    for l in open(os.environ.get('CGPR_STRINGS', os.path.join(os.path.dirname(__file__),'estr.txt')),encoding='latin1'):
        i=l.find('"'); s=l[i+1:l.rstrip().rfind('"')]
        cand={s}
        for w in re.findall(r'[A-Za-z_][A-Za-z0-9_]*',s): cand.add(w)
        for w in list(cand):
            for pre in ('CCPLdrUIBehavior','CCPLdr','CPOLdr','CMOLdr','CComponent','CIE','CFE','CBE','CSE','CCE','CVE','C'):
                if w.startswith(pre) and len(w)>len(pre)+1: cand.add(w[len(pre):])
        for extra in ('Name','Value','String','Text','Default','DefaultValue','Min','Max','Step','Values','Labels','Label','Options','Entries','Items','Tooltip','TooltipText','LocKey','TextKey','Setting','SettingKey','Data','Type','Index','Enabled','Visible','Hidden','Count','Size','Mode','Id','ID','Scene','Target','Source','Format','Bool','Int','Float','Ints','Bools','Strings','Keys','Key','Key2','DataSource','Expression','Evaluator','Flags','Options','Choices','Choice','EntryText','HeaderText','Description','Locked','Disabled','Platform','Category'):
            cand.add(extra)
        for w in cand:
            if 1<len(w)<80:
                m.setdefault(f1(w),w)
                if w.startswith('m_'): m.setdefault(f1(w[2:]),w[2:])
    return m
