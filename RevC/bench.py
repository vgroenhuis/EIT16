"""EIT16 C raw UDP logger and nominal resistor-ring check. Python 3.10+."""
import binascii,cmath,csv,math,socket,struct,sys
def decode(raw):
    if len(raw)!=30 or binascii.crc_hqx(raw[:27],65535)!=int.from_bytes(raw[27:29],'big'):
        raise ValueError('ADC CRC')
    return [int.from_bytes(raw[i:i+3],'big',signed=True) for i in range(3,27,3)]
def group(packets):
    fields=[];chunks={}
    for pkt in packets:
        if len(pkt)!=978:raise ValueError('size')
        magic,seq,us,hz,addr,flag,idx,total=struct.unpack_from('<IIIHBBBB',pkt)
        if magic!=0x43363145 or flag or total!=4 or idx>=4 or hz not in (1000,2000):raise ValueError('header or timing')
        if addr!=((seq%16)|(((seq+1)%16)<<4)):raise ValueError('drive')
        fields.append(pkt[:16]);chunks[idx]=pkt[18:]
    if len(set(fields))!=1 or len(chunks)!=4:raise ValueError('incomplete')
    raw=b''.join(chunks[i] for i in range(4))
    z=[0j]*16
    for j in range(64):
        v=decode(raw[j*60:j*60+30])+decode(raw[j*60+30:j*60+60])
        if max(map(abs,v))>=8300000:raise ValueError('clipping')
        ph=cmath.exp(-2j*math.pi*j*hz/8000)
        for k in range(16):z[k]+=v[k]*ph/32
    if abs(z[15])<5000:raise ValueError('weak shunt')
    dv=z[:15]+[-sum(z[:15])]
    return [(seq,us,hz,1+seq%16,1+(seq+1)%16,1+i,1+(i+1)%16,(2000*dv[i]/z[15])) for i in [(seq+j)%16 for j in range(2,15)]]
def trial(s,hz):
    raw=bytearray()
    for j in range(64):
        t=math.sin(2*math.pi*j*hz/8000+.43)
        ch=[round(t*(150000 if i==s else -10000)) for i in range(15)]+[round(320000*t)]
        for base in (0,8):
            b=bytes(3)+b''.join(v.to_bytes(3,'big',signed=True) for v in ch[base:base+8])
            raw+=b+binascii.crc_hqx(b,65535).to_bytes(2,'big')+bytes(1)
    return [struct.pack('<IIIHBBBB',0x43363145,s,125*s,hz,s|(((s+1)%16)<<4),0,i,4)+raw[i*960:(i+1)*960] for i in range(4)]
def selftest():
    for hz in [1000,2000]:
        rows=[r for s in range(16) for r in group(trial(s,hz)[::-1])]
        assert len(set(r[3:7] for r in rows))==208
        assert max(abs(r[-1]+62.5) for r in rows)<0.05
        p=trial(0,hz)
        for bad in (p[:3],[p[0][:22]+bytes([p[0][22]^1])+p[0][23:]]+p[1:]):
            try:group(bad)
            except ValueError:continue
            raise AssertionError('bad frame accepted')
    print('PASS: 208 ring readings per frequency, reordered fragments, lost fragment and corrupt CRC')
def listen(ip):
    sock=socket.socket(socket.AF_INET,socket.SOCK_DGRAM);sock.bind(('',5055))
    groups={};last=None;writer=csv.writer(sys.stdout)
    writer.writerow('seq time_us hz drive return senseP senseN real_ohm imag_ohm'.split())
    with open('capture.bin','xb') as f:
        while True:
            pkt,src=sock.recvfrom(2048)
            if src[0]!=ip or len(pkt)!=978:continue
            f.write(pkt);key=pkt[:16]
            groups.setdefault(key,{})[pkt[16]]=pkt
            if len(groups)>32:del groups[next(iter(groups))]
            if len(groups.get(key,{}))!=4:continue
            try:rows=group(groups.pop(key).values())
            except ValueError as err:print(err,file=sys.stderr);continue
            seq=rows[0][0]
            if last is not None and seq!=last+1:print('sequence discontinuity',last,seq,file=sys.stderr)
            last=seq
            for *meta,z in rows:writer.writerow(meta+[z.real,z.imag])
            sys.stdout.flush()
if __name__=='__main__':
    if len(sys.argv)==2 and sys.argv[1]=='--test':selftest()
    elif len(sys.argv)==2:listen(sys.argv[1])
    else:print('python bench.py --test   or   python bench.py DEVICE_IPV4 > trial.csv')
