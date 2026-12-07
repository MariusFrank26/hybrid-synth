#!/usr/bin/env python3
"""Writes the factory preset table into Source/Presets.h. Sample indices are 0-based positions in the manifest ('RIO - OBERHEIM n' = n-1)."""
import re,sys
def S(a,b,m=.5,y=.5,lvl=.85): return f"mx_o1=0 mx_o2=0 s_lvl={lvl} s_a={a}i s_b={b}i s_morph={m} s_y={y}"
PADENV="a_a=.35s a_s=1 a_r=1.3s f_cut=6500Hz f_res=.08 f_env=.12 f_a=.4s f_d=1s f_s=.8 f_r=1s"
SWELLENV="a_a=.05s a_s=1 a_r=.7s f_cut=5000Hz f_res=.12 f_env=.35 f_a=.1s f_d=.7s f_s=.6 f_r=.5s"
STAB="a_a=.003s a_d=.45s a_s=0 a_r=.2s f_cut=4500Hz f_res=.2 f_env=.4 f_d=.2s f_s=.1"
SUST="a_a=.005s a_s=1 a_r=.5s f_cut=8000Hz f_res=.05 f_env=.1 f_d=.5s f_s=.8"
BANKS=[
("Classics",[
 ("Brass Swell",   S(3,11,.4)+" mx_o1=.2 "+SWELLENV+" m_drift=.3 w_auto=.3 w_amt=.15 w_f1=1 w_f2=1 l_rate=.5 l_delay=.5 sh_on=1 sh_range=1 sh_pitch=.53 sh_time=.08 sh_mix=.25 d_on=1 d_time=.3 d_rep=.2 d_mix=.15 fx_space=.3 ped_mode=2"),
 ("Ensemble",      S(14,30,.5)+" "+PADENV+" m_drift=.35 w_auto=.5 w_amt=.2 w_filt=1 w_f1=0 w_f2=0 l_rate=.2 gr_on=1 gr_size=.7 gr_dens=.55 gr_scat=.3 gr_pitch=1 gr_mix=.18 d_on=1 d_time=.5 d_rep=.3 d_wob=.5 d_mix=.15 p_depth=.3 p_rate=.2 fx_space=.45 ped_mode=1"),
 ("Sync Choir",    S(4,45,.6,.55)+" "+SWELLENV+" f_res=.3 sh_on=1 sh_range=2 sh_pitch=1 sh_time=.45 sh_rep=.4 sh_mix=.25 d_on=1 d_time=.5 d_rep=.4 d_mix=.25 p_depth=.2 p_dest=1 p_rate=.45 fx_space=.4 ped_mode=0"),
 ("Sub Layer",     S(61,7,.15,.4,.7)+" mx_o1=.35 o1_freq=-12st f_cut=700Hz f_res=.2 f_env=.4 f_d=.25s f_s=.4 a_a=.005s a_s=1 a_r=.15s m_drive=.35 fx_space=.05"),
 ("Glass Keys",    S(55,57,.5,.6)+" "+STAB+" a_d=.9s f_cut=7000Hz sh_on=1 sh_range=2 sh_pitch=1 sh_time=.45 sh_rep=.55 sh_mix=.35 d_on=1 d_time=.4 d_rep=.45 d_wave=1 d_mix=.25 gr_on=1 gr_size=.3 gr_dens=.6 gr_scat=.5 gr_pitch=3 gr_mix=.2 p_tone=.9 p_depth=.25 p_dest=2 p_rate=.45 fx_space=.4 ped_mode=2"),
 ("Tape Strings",  S(15,53,.5)+" "+PADENV+" m_drift=.4 w_auto=.7 w_amt=.25 w_filt=1 w_f1=0 w_f2=0 l_rate=.2 d_on=1 d_time=.62 d_rep=.5 d_wob=.7 d_wave=2 d_mix=.3 gr_on=1 gr_size=.8 gr_dens=.7 gr_scat=.5 gr_pitch=1 gr_mix=.3 p_tone=.6 p_depth=.35 p_dest=2 p_rate=.15 fx_space=.55 ped_mode=1"),
 ("Clav Stab",     S(29,43,.3)+" "+STAB+" m_drive=.2 d_on=1 d_time=.3 d_rep=.3 d_wob=.3 d_mix=.2 sh_on=1 sh_range=1 sh_pitch=.9 sh_time=.2 sh_rep=.2 sh_mix=.15 fx_space=.1"),
 ("Leslie Pad",    S(22,36,.4)+" "+PADENV+" m_drift=.2 l_rate=.55 w_auto=.4 w_amt=.1 w_f1=1 w_f2=1 gr_on=1 gr_size=.9 gr_dens=.8 gr_scat=.1 gr_pitch=3 gr_mix=.15 m_drive=.2 fx_space=.5 ped_mode=1"),
]),
("Hip-Hop",[
 ("Dust Keys",     S(8,37,.3,.4)+" "+STAB+" a_d=.8s f_cut=2500Hz m_drift=.45 m_drive=.3 d_on=1 d_time=.5 d_rep=.3 d_wob=.7 d_wave=2 d_mix=.28 gr_on=1 gr_size=.4 gr_dens=.5 gr_scat=.3 gr_pitch=1 gr_mix=.12 p_tone=.5 p_depth=.3 p_dest=2 p_rate=.2 fx_space=.3 ped_mode=0"),
 ("Crypt Pad",     S(7,23,.5,.55)+" "+PADENV+" f_cut=1500Hz m_drift=.5 m_drive=.2 w_auto=.8 w_amt=.3 w_filt=1 w_f1=0 w_f2=0 l_rate=.18 gr_on=1 gr_size=.9 gr_dens=.5 gr_scat=.7 gr_pitch=0 gr_dir=1 gr_mix=.45 sh_on=1 sh_range=0 sh_pitch=.5 sh_time=.6 sh_rep=.55 sh_mix=.3 sh_rampon=1 sh_ramp=.8 sh_sweep=1 p_tone=.5 p_depth=.4 p_dest=3 p_rate=.1 fx_space=.6 ped_mode=1"),
 ("Boom Sub",      S(61,0,.0,.4,.8)+" mx_o2=.5 o2_saw=0 o2_tri=1 o2_freq=-12st f_cut=500Hz f_res=.15 f_env=.2 f_d=.3s f_s=.5 a_a=.003s a_s=1 a_r=.25s m_drive=.5 m_glide=.12 p_tone=.4 fx_space=.04"),
 ("Soul Sample",   S(16,39,.45,.45)+" "+STAB+" a_d=1.2s f_cut=2200Hz m_drift=.45 m_drive=.3 d_on=1 d_time=.45 d_rep=.3 d_wob=.5 d_mix=.2 p_tone=.55 fx_space=.3 ped_mode=0"),
 ("Dread Drone",   S(26,65,.5,.6)+" "+PADENV+" f_cut=900Hz f_res=.3 m_drift=.6 m_drive=.3 w_auto=.9 w_amt=.3 w_filt=1 w_f1=0 w_f2=0 l_rate=.12 d_on=1 d_time=.7 d_rep=.6 d_wob=.5 d_mix=.35 gr_on=1 gr_size=1 gr_dens=.8 gr_scat=.8 gr_pitch=0 gr_dir=2 gr_mix=.5 sh_on=1 sh_range=0 sh_pitch=.25 sh_time=.7 sh_rep=.5 sh_mix=.25 p_tone=.4 p_depth=.5 p_dest=1 p_rate=.08 fx_space=.7 ped_mode=1"),
 ("Horn Chop",     S(18,47,.4)+" "+STAB+" a_d=.35s m_drift=.3 m_drive=.3 d_on=1 d_time=.45 d_rep=.3 d_mix=.2 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.1 sh_mix=.15 fx_space=.3"),
 ("Vinyl Pad",     S(30,44,.35,.4)+" "+PADENV+" f_cut=2800Hz mx_noise=.04 m_drift=.5 m_drive=.25 w_auto=.5 w_amt=.2 w_filt=1 w_f1=0 w_f2=0 l_rate=.25 d_on=1 d_time=.5 d_rep=.35 d_wob=.8 d_wave=2 d_mix=.25 p_tone=.45 fx_space=.4 ped_mode=0"),
 ("G Whine",       S(19,2,.5)+" "+SUST+" f_cut=4000Hz f_res=.3 m_glide=.5 m_drift=.3 l_rate=.6 l_delay=.4 w_auto=.35 w_amt=.2 w_f1=1 w_f2=1 d_on=1 d_time=.45 d_rep=.3 d_wob=.5 d_mix=.22 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.3 sh_rep=.25 sh_mix=.18 fx_space=.2 ped_mode=0"),
]),
("R&B / Soul",[
 ("Silk Pad",      S(31,59,.5,.55)+" "+PADENV+" m_drift=.35 w_auto=.55 w_amt=.25 w_filt=1 w_f1=0 w_f2=0 l_rate=.25 d_on=1 d_time=.5 d_rep=.2 d_wob=.5 d_mix=.2 gr_on=1 gr_size=.8 gr_dens=.6 gr_scat=.3 gr_pitch=2 gr_mix=.18 p_tone=.75 p_depth=.3 p_rate=.2 fx_space=.5 ped_mode=1"),
 ("Tine Keys",     S(57,29,.3,.5)+" "+STAB+" a_d=1.4s f_cut=3500Hz m_drift=.3 w_auto=.4 w_amt=.15 w_filt=1 w_f1=0 w_f2=0 l_rate=.28 d_on=1 d_time=.4 d_rep=.3 d_wob=.7 d_mix=.2 p_tone=.7 fx_space=.3"),
 ("Soft Horns",    S(11,58,.5,.5)+" "+SWELLENV+" f_cut=3000Hz m_drift=.3 l_rate=.5 l_delay=.6 w_auto=.25 w_amt=.2 w_f1=1 w_f2=1 sh_on=1 sh_range=1 sh_pitch=.52 sh_time=.1 sh_mix=.25 fx_space=.4 ped_mode=2"),
 ("Slow Strings",  S(36,54,.5,.5)+" "+PADENV+" m_drift=.4 l_rate=.3 w_auto=.5 w_amt=.25 w_filt=1 w_f1=1 w_f2=1 d_on=1 d_time=.6 d_rep=.2 d_wob=.4 d_mix=.2 gr_on=1 gr_size=.75 gr_dens=.6 gr_scat=.3 gr_pitch=3 gr_mix=.22 p_depth=.25 p_dest=3 p_rate=.15 fx_space=.5 ped_mode=1"),
 ("Glass Bell",    S(55,67,.4,.6)+" "+STAB+" a_d=1.6s f_cut=9000Hz sh_on=1 sh_range=2 sh_pitch=1 sh_time=.5 sh_rep=.6 sh_mix=.4 gr_on=1 gr_size=.35 gr_dens=.5 gr_scat=.6 gr_pitch=3 gr_mix=.2 p_tone=.9 p_depth=.3 p_dest=2 p_rate=.3 fx_space=.5 ped_mode=2"),
 ("Warm Bass",     S(61,28,.2,.4,.7)+" mx_o1=.3 o1_freq=-12st f_cut=550Hz f_env=.3 f_d=.3s f_s=.5 a_a=.004s a_s=1 a_r=.15s m_drive=.3 p_tone=.5 fx_space=.04"),
 ("Smooth Lead",   S(12,19,.4)+" "+SUST+" f_cut=3500Hz f_res=.2 m_glide=.25 m_drift=.3 l_rate=.6 l_delay=.55 w_auto=.3 w_amt=.2 w_f1=1 w_f2=1 d_on=1 d_time=.4 d_rep=.3 d_wob=.5 d_mix=.2 sh_on=1 sh_range=1 sh_pitch=.9 sh_time=.5 sh_rep=.3 sh_mix=.12 p_tone=.7 fx_space=.3 ped_mode=0"),
 ("Velvet Chord",  S(14,4,.5,.55)+" "+PADENV+" f_cut=3500Hz m_drift=.35 l_rate=.3 w_auto=.45 w_amt=.2 w_filt=1 w_f1=0 w_f2=0 gr_on=1 gr_size=.6 gr_dens=.5 gr_scat=.25 gr_pitch=2 gr_mix=.25 d_on=1 d_time=.45 d_rep=.25 d_wob=.5 d_mix=.15 p_depth=.2 p_rate=.25 fx_space=.4 ped_mode=1"),
]),
("Pop / 80s",[
 ("Big Brass",     S(46,20,.5)+" mx_o1=.15 "+SWELLENV+" f_cut=6000Hz m_drift=.3 l_rate=.5 l_delay=.5 w_auto=.25 w_amt=.2 w_f1=1 w_f2=1 sh_on=1 sh_range=1 sh_pitch=.52 sh_time=.08 sh_mix=.3 d_on=1 d_time=.25 d_rep=.15 d_mix=.12 fx_space=.3 ped_mode=2"),
 ("Synthwave Pad", S(54,70,.5,.6)+" "+PADENV+" f_cut=8000Hz m_drift=.35 w_auto=.5 w_amt=.25 w_filt=1 w_f1=0 w_f2=0 l_rate=.25 d_on=1 d_time=.55 d_rep=.45 d_wave=1 d_mix=.3 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.55 sh_rep=.35 sh_mix=.15 p_depth=.3 p_rate=.3 fx_space=.5 ped_mode=0"),
 ("Arp Pluck",     S(55,56,.4,.55)+" "+STAB+" a_d=.3s f_cut=5000Hz f_env=.5 f_d=.15s m_drift=.2 d_on=1 d_time=.5 d_rep=.4 d_mix=.3 gr_on=1 gr_size=.25 gr_dens=.6 gr_scat=.4 gr_pitch=3 gr_mix=.15 p_depth=.3 p_dest=1 p_rate=.45 fx_space=.3 ped_mode=0"),
 ("Stadium Lead",  S(25,63,.45)+" mx_o1=.2 "+SUST+" f_cut=5000Hz m_glide=.1 m_drift=.3 m_drive=.25 l_rate=.58 l_delay=.55 w_auto=.3 w_amt=.2 w_f1=1 w_f2=1 d_on=1 d_time=.5 d_rep=.3 d_mix=.25 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.2 sh_mix=.12 fx_space=.4 ped_mode=0"),
 ("Detune Stack",  S(1,20,.5)+" mx_o1=.2 mx_o2=.2 o2_fine=25c "+PADENV+" f_cut=5000Hz m_drift=.5 l_rate=.3 w_auto=.35 w_amt=.2 w_p1=1 w_p2=1 w_f1=0 w_f2=0 sh_on=1 sh_range=1 sh_pitch=.53 sh_time=.06 sh_mix=.4 fx_space=.2 ped_mode=2"),
 ("Pop Bass",      S(61,31,.2,.4,.6)+" mx_o1=.4 o1_freq=-12st f_cut=900Hz f_res=.2 f_env=.4 f_d=.2s f_s=.6 a_a=.003s a_s=1 a_r=.1s m_drive=.25 fx_space=.05"),
 ("Bell Keys",     S(57,67,.5,.6)+" "+STAB+" a_d=1.2s f_cut=8000Hz m_drift=.3 sh_on=1 sh_range=2 sh_pitch=1 sh_time=.5 sh_rep=.5 sh_mix=.35 d_on=1 d_time=.35 d_rep=.3 d_mix=.15 p_tone=.85 p_depth=.2 p_dest=2 p_rate=.35 fx_space=.45 ped_mode=2"),
 ("Wide Strings",  S(53,15,.5)+" "+PADENV+" m_drift=.4 l_rate=.3 w_auto=.5 w_amt=.25 w_p1=1 w_p2=1 w_f1=0 w_f2=0 sh_on=1 sh_range=1 sh_pitch=.52 sh_time=.12 sh_mix=.4 gr_on=1 gr_size=.7 gr_dens=.6 gr_scat=.3 gr_pitch=1 gr_mix=.15 fx_space=.4 ped_mode=2"),
]),
("Unique",[
 ("Morph Pad",     S(7,53,.5,.65)+" "+PADENV+" m_drift=.45 w_auto=.6 w_amt=.3 w_filt=1 w_f1=0 w_f2=0 l_rate=.15 gr_on=1 gr_size=.7 gr_dens=.6 gr_scat=.5 gr_pitch=3 gr_mix=.3 sh_on=1 sh_range=2 sh_pitch=1 sh_mix=.3 sh_time=.55 sh_rep=.55 d_on=1 d_time=.6 d_rep=.5 d_mix=.25 p_depth=.5 p_dest=3 p_rate=.12 fx_space=.6 ped_mode=2"),
 ("Reverse Bloom", S(31,14,.5,.6)+" s_rev=1 "+PADENV+" a_a=.05s gr_on=1 gr_size=.8 gr_dens=.6 gr_scat=.6 gr_pitch=1 gr_dir=1 gr_mix=.35 d_on=1 d_time=.6 d_rep=.5 d_mix=.3 p_depth=.4 p_dest=0 p_rate=.15 fx_space=.6 ped_mode=1"),
 ("Texture Bed",   S(41,71,.5,.6)+" "+PADENV+" a_a=.8s a_r=2s m_drift=.5 w_auto=.7 w_amt=.3 w_filt=1 w_f1=0 w_f2=0 l_rate=.1 gr_on=1 gr_size=.9 gr_dens=.9 gr_scat=.8 gr_pitch=2 gr_dir=2 gr_mix=.45 p_depth=.5 p_dest=2 p_rate=.1 fx_space=.65 ped_mode=1"),
 ("Hit Machine",   S(24,64,.5,.5)+" "+STAB+" a_d=.8s f_cut=7000Hz m_drive=.3 d_on=1 d_time=.35 d_rep=.45 d_wob=.4 d_mix=.3 sh_on=1 sh_range=0 sh_pitch=1 sh_time=.25 sh_rep=.5 sh_mix=.3 p_depth=.3 p_dest=1 p_rate=.5 fx_space=.35 ped_mode=0"),
 ("Offset Swell",  S(13,40,.5,.55)+" s_start=.35 "+SWELLENV+" a_a=.02s gr_on=1 gr_size=.5 gr_dens=.5 gr_scat=.4 gr_pitch=2 gr_mix=.2 d_on=1 d_time=.5 d_rep=.4 d_mix=.2 p_depth=.3 p_rate=.2 fx_space=.45 ped_mode=1"),
 ("Octave Bloom",  S(21,52,.5)+" "+PADENV+" s_tune=12st m_drift=.4 w_auto=.5 w_amt=.2 w_filt=1 w_f1=0 w_f2=0 sh_on=1 sh_range=2 sh_pitch=1 sh_time=.5 sh_rep=.5 sh_mix=.3 fx_space=.5 ped_mode=2"),
 ("Fifth Choir",   S(4,18,.5)+" "+PADENV+" s_tune=7st m_drift=.4 l_rate=.22 w_auto=.5 w_amt=.2 w_filt=1 w_f1=0 w_f2=0 gr_on=1 gr_size=.8 gr_dens=.6 gr_scat=.35 gr_pitch=2 gr_mix=.25 d_on=1 d_time=.55 d_rep=.4 d_mix=.2 fx_space=.55 ped_mode=1"),
 ("Noise Riser",   S(48,33,.5,.7)+" "+PADENV+" a_a=3s f_cut=.2 f_env=.9 f_kbd=0 f_a=4s f_s=1 f_res=.4 gr_on=1 gr_size=.3 gr_dens=.9 gr_scat=.9 gr_pitch=3 gr_dir=2 gr_mix=.5 sh_on=1 sh_range=2 sh_pitch=1 sh_rampon=1 sh_ramp=.5 sh_sweep=0 sh_time=.3 sh_rep=.5 sh_mix=.4 p_depth=.5 p_dest=0 p_rate=.6 fx_space=.6 ped_mode=1"),
]),
]
out=["        // generated by Tools/make_presets.py (sample indices = position in sounds/manifest.json)"]
names=[]
for bi,(bn,ps) in enumerate(BANKS):
    assert len(ps)==8,(bn,len(ps))
    out.append(f"        // ---------------- Bank {bi+1}: {bn}")
    for n,spec in ps:
        assert len(n)<=13,n
        out.append(f'        {{ "{n}", "{spec}" }},')
src=open(sys.argv[1] if len(sys.argv)>1 else 'Source/Presets.h').read()
a=src.index("        // ---------------- Bank 1"); b=src.index("    };\n    return p;")
# also the generated-comment variant
src=src[:a]+"\n".join(out)+"\n"+src[b:]
src=re.sub(r'static const char\* n\[\] = \{[^}]*\};','static const char* n[] = { '+", ".join('"%s"'%b[0] for b in BANKS)+' };',src)
open('Source/Presets.h','w').write(src)
print("wrote",sum(len(p) for _,p in BANKS),"patches")
