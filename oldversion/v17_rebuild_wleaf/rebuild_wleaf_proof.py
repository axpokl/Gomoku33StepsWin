import struct, sys, csv
from collections import defaultdict, deque, Counter
BOARD=15
SIDE_BLACK=0; SIDE_WHITE=1
LABEL_W=2; LABEL_L=3
CALC_UNKNOWN=0; CALC_W=1; CALC_L=2; CALC_FAIL=3
TERM_NONE=0; TERM_BLACK=1; TERM_WHITE=2; TERM_BOTH=3
NODE_FMT='<4Q4Q18i10H9B3x'
EDGE_FMT='<6i4B'
HEADER_FMT='<8s10i8i'
NODE_SIZE=168; EDGE_SIZE=28; HEADER_SIZE=80

def coord(pos):
    if pos<0: return ''
    return chr(97+pos%15)+str(pos//15+1)
def lab(x): return {0:'none',1:'null',2:'w',3:'l',4:'other'}.get(x,str(x))
def side(x): return 'b' if x==0 else 'w'
def calcname(x): return {CALC_W:'w',CALC_L:'l',CALC_FAIL:'fail',CALC_UNKNOWN:'unknown'}.get(x,str(x))

def key_from_masks(black, white, s):
    def list_coords(mask):
        ss=[]
        for x in range(BOARD):
            for y in range(BOARD):
                p=y*BOARD+x
                if (mask[p>>6]>>(p&63))&1:
                    ss.append(coord(p))
        return ''.join(ss)
    return f"f-15-15-{list_coords(black)}-{list_coords(white)}-{'b' if s==SIDE_BLACK else 'w'}"

def parse_tree(path):
    data=open(path,'rb').read()
    h=struct.unpack_from(HEADER_FMT,data,0)
    magic,ver,bs,mw,tc,ec,root,maxply,rad,ratio,strict,*res=h
    if magic!=b'G33TREE6' or ver!=6 or bs!=15 or mw!=4: raise RuntimeError('bad tree')
    nodes=[]; off=HEADER_SIZE
    for i in range(tc):
        vals=struct.unpack_from(NODE_FMT,data,off+i*NODE_SIZE)
        ints=vals[8:26]; shorts=vals[26:36]; chars=vals[36:45]
        n={
            'black':vals[0:4], 'white':vals[4:8],
            'pos_idx':ints[0], 'parent':ints[1], 'first_child':ints[2], 'last_child':ints[3], 'left':ints[4], 'right':ints[5],
            'first_edge':ints[6], 'last_edge':ints[7], 'next_ply':ints[8], 'hash_next':ints[9],
            'move_pos':ints[10], 'chosen_pos':ints[11], 'default_pos':ints[12], 'orig_value':ints[13], 'orig_depth':ints[14], 'calc_depth':ints[15],
            'child_count':ints[16], 'edge_count':ints[17],
            'ply':shorts[0], 'legal_count':shorts[1], 'near_count':shorts[2], 'near_found_count':shorts[3], 'near_missing_count':shorts[4],
            'far_count':shorts[5], 'far_found_count':shorts[6], 'far_assumed_count':shorts[7], 'default_count':shorts[8], 'default_total':shorts[9],
            'side':chars[0], 'terminal':chars[1], 'bound':chars[2], 'label':chars[3], 'calc':chars[4], 'duplicate':chars[5],
            'used_default':chars[6], 'far_explicit_fail':chars[7], 'reserved':chars[8],
        }
        nodes.append(n)
    off += tc*NODE_SIZE
    edges=[]; out=defaultdict(list)
    for i in range(ec):
        vals=struct.unpack_from(EDGE_FMT,data,off+i*EDGE_SIZE)
        e={'parent':vals[0], 'child':vals[1], 'move_pos':vals[2], 'next':vals[3], 'left':vals[4], 'right':vals[5], 'is_transpose':vals[6]}
        edges.append(e); out[e['parent']].append((i,e))
    header={'tree_count':tc,'edge_count':ec,'root':root,'maxply':maxply,'rad':rad,'ratio':ratio,'strict':strict}
    return header,nodes,edges,out

def build_key_index(nodes):
    d={}
    for i,n in enumerate(nodes):
        d[(n['black'],n['white'],n['side'])]=i
    return d

def proof_dir(n):
    # W nodes are after black move: side=w,label=w. L nodes are after white move: side=b,label=l.
    if n['side']==SIDE_WHITE and n['label']==LABEL_W: return 'W'
    if n['side']==SIDE_BLACK and n['label']==LABEL_L: return 'L'
    return 'X'

def rebuild(original_path, wl_path, out_csv, out_summary, out_errors):
    oh,on,oe,oout = parse_tree(original_path)
    wh,wn,we,wout = parse_tree(wl_path)
    oidx=build_key_index(on)
    maxply=max(n['ply'] for n in wn) if wn else 0
    byply=defaultdict(list)
    for i,n in enumerate(wn): byply[n['ply']].append(i)
    state=[CALC_FAIL]*len(wn)
    depth=[-1]*len(wn)
    chosen_edge=[-1]*len(wn)
    meaningful_children=[[] for _ in wn]
    errors=[]
    # precheck original labels
    orig_label=[]
    for i,n in enumerate(wn):
        j=oidx.get((n['black'],n['white'],n['side']))
        orig_label.append(on[j]['label'] if j is not None else -1)
        if j is None:
            errors.append(('missing_original',i,key_from_masks(n['black'],n['white'],n['side']),'not found in original tree'))
    for ply in range(maxply,-1,-1):
        for idx in byply[ply]:
            n=wn[idx]
            d=proof_dir(n)
            if d=='X':
                state[idx]=CALC_FAIL; depth[idx]=-1; continue
            if d=='W':
                # W can be a leaf. If it has non-leaf/meaningful L replies, include them only if all are verified.
                # L leaf replies are ignored by design.
                m=[]; bad=[]
                for ei,e in wout.get(idx,[]):
                    c=e['child']; cn=wn[c]
                    if proof_dir(cn)!='L':
                        continue
                    # L leaf is not meaningful and should be removed.
                    if cn['edge_count']==0 or len(wout.get(c,[]))==0:
                        continue
                    if state[c]==CALC_L:
                        m.append(ei)
                    else:
                        bad.append(ei)
                if bad:
                    state[idx]=CALC_FAIL; depth[idx]=-1
                else:
                    state[idx]=CALC_W
                    meaningful_children[idx]=m
                    if m:
                        depth[idx]=max(depth[we[ei]['child']]+1 for ei in m)
                    else:
                        depth[idx]=0
            else: # L, black to move must choose one verified W child
                best=None
                for ei,e in wout.get(idx,[]):
                    c=e['child']; cn=wn[c]
                    if proof_dir(cn)!='W' or state[c]!=CALC_W: continue
                    # primary: original W depth; secondary: subtree depth; tertiary: orig value abs? then move
                    od=cn['orig_depth'] if cn['orig_depth']>0 else 10**9
                    tup=(od, depth[c] if depth[c]>=0 else 10**9, e['move_pos'], ei)
                    if best is None or tup<best:
                        best=tup
                if best is not None:
                    state[idx]=CALC_L; depth[idx]=depth[we[best[3]]['child']]+1; chosen_edge[idx]=best[3]
                else:
                    state[idx]=CALC_FAIL; depth[idx]=-1
    root=wh['root']
    root_ok = (root>=0 and state[root]==CALC_W)
    # extract as path tree from root. Duplicate transposes per path for unambiguous CSV.
    rows=[]; err_count=0; leaf_count=0; leaf_w=0
    next_pid=0
    def add_path_node(widx,parent_pid,path_moves):
        nonlocal next_pid,leaf_count,leaf_w,err_count
        pid=next_pid; next_pid+=1
        n=wn[widx]
        d=proof_dir(n)
        keep_edges=[]
        if d=='W': keep_edges=meaningful_children[widx]
        elif d=='L' and chosen_edge[widx]>=0: keep_edges=[chosen_edge[widx]]
        is_leaf = len(keep_edges)==0
        # Original W leaf check
        orig_i=oidx.get((n['black'],n['white'],n['side']))
        orig_lab=on[orig_i]['label'] if orig_i is not None else -1
        orig_depth=on[orig_i]['orig_depth'] if orig_i is not None else -1
        if is_leaf:
            leaf_count+=1
            if d=='W' and orig_lab==LABEL_W:
                leaf_w+=1
            else:
                err_count+=1
                errors.append(('bad_leaf',widx,key_from_masks(n['black'],n['white'],n['side']),f'dir={d} orig_label={lab(orig_lab)}'))
        row={
            'proof_id':pid,'parent_proof_id':parent_pid,'source_tree_id':widx,'ply':n['ply'],'side':side(n['side']),
            'move':coord(n['move_pos']),'path':' '.join(path_moves),'key':key_from_masks(n['black'],n['white'],n['side']),
            'original_label':lab(orig_lab),'original_depth':orig_depth,'original_value':on[orig_i]['orig_value'] if orig_i is not None else '',
            'proof_dir':d,'verified_label':calcname(state[widx]),'verified_depth':depth[widx],
            'chosen_move':coord(we[chosen_edge[widx]]['move_pos']) if chosen_edge[widx]>=0 else '',
            'kept_child_count':len(keep_edges),'source_edge_count':n['edge_count'],'is_leaf':'yes' if is_leaf else 'no',
            'terminal':n['terminal']
        }
        rows.append(row)
        for ei in keep_edges:
            e=we[ei]
            add_path_node(e['child'], pid, path_moves+[coord(e['move_pos'])])
    if root_ok:
        add_path_node(root,-1,[coord(wn[root]['move_pos'])])
    # write CSV
    fields=['proof_id','parent_proof_id','source_tree_id','ply','side','move','path','key','original_label','original_depth','original_value','proof_dir','verified_label','verified_depth','chosen_move','kept_child_count','source_edge_count','is_leaf','terminal']
    with open(out_csv,'w',newline='') as f:
        w=csv.DictWriter(f,fields); w.writeheader(); w.writerows(rows)
    with open(out_errors,'w',newline='') as f:
        w=csv.writer(f); w.writerow(['type','source_tree_id','key','detail']); w.writerows(errors)
    max_path_ply=max((r['ply'] for r in rows), default=0)
    with open(out_summary,'w',newline='') as f:
        def line(k,v): f.write(f'{k}={v}\r\n')
        f.write('Gomoku33StepsWin rebuilt W-leaf proof summary\r\n')
        line('original_tree_nodes',len(on)); line('wl_tree_nodes',len(wn)); line('wl_tree_edges',len(we));
        line('root_verified','yes' if root_ok else 'no'); line('root_verified_label',calcname(state[root]) if root>=0 else 'missing'); line('root_verified_depth',depth[root] if root>=0 else -1)
        line('proof_path_nodes',len(rows)); line('proof_leaf_count',leaf_count); line('proof_w_leaf_count',leaf_w); line('leaf_error_count',err_count); line('verification_errors',len(errors)); line('max_output_ply',max_path_ply)
        line('result','ok' if root_ok and err_count==0 and not errors else 'failed')
    return rows, errors

if __name__=='__main__':
    if len(sys.argv)!=6:
        print('usage: rebuild_wleaf_proof.py original_tree.g33 tree35_wl.g33 nodes.csv summary.txt errors.csv')
        sys.exit(1)
    rebuild(*sys.argv[1:])
