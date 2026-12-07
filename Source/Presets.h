#pragma once
#include "Params.h"
#include <map>
#include <cmath>
#include <string>

namespace hps
{
// Patch specs are "key=value" lists. Values may carry units:
//  Hz (f_cut), st (o1_freq/o2_freq semitones), c (o2_fine cents), s (envelope seconds); plain numbers are 0..1 / 0 / 1 / choice index.
struct Patch { const char* name; const char* spec; };

inline const Patch* factoryPatches()
{
    static const Patch p[40] = {
        // ---------------- Bank 1: Classics (alive: drift + auto-mod + pedal chains)
        { "Brass Section","o2_fine=7c m_drift=.3 f_cut=800Hz f_res=.1 f_env=.6 f_a=.1s f_d=.35s f_s=.4 f_r=.15s a_a=.05s a_d=.3s a_s=.85 a_r=.15s l_rate=.5 l_delay=.5 w_auto=.3 w_amt=.25 w_f1=1 w_f2=1 sh_on=1 sh_range=1 sh_pitch=.53 sh_time=.08 sh_mix=.3 d_on=1 d_time=.3 d_rep=.2 d_mix=.15 p_tone=.7 fx_space=.3 ped_mode=2" },
        { "Ensemble Str", "o1_pulse=1 o1_pw=.5 o2_fine=11c m_drift=.35 f_cut=2200Hz f_env=.12 f_a=.6s a_a=.5s a_s=.9 a_r=.8s l_rate=.35 w_auto=.6 w_amt=.3 w_p1=1 w_p2=1 w_f1=0 w_f2=0 gr_on=1 gr_size=.7 gr_dens=.55 gr_scat=.3 gr_pitch=1 gr_mix=.22 d_on=1 d_time=.5 d_rep=.3 d_wob=.5 d_mix=.18 p_depth=.3 p_dest=0 p_rate=.2 fx_space=.45 ped_mode=1" },
        { "Sync Screamer","o1_sync=1 o2_freq=9st f_cut=3200Hz f_res=.25 f_env=.45 f_d=.5s pm_env=.4 pm_f2=1 pm_filt=0 m_glide=.12 m_drive=.3 a_r=.2s l_rate=.55 l_delay=.6 w_auto=.2 w_amt=.15 w_f1=1 w_f2=0 d_on=1 d_time=.55 d_rep=.45 d_wob=.4 d_mix=.3 sh_on=1 sh_range=2 sh_pitch=1 sh_time=.55 sh_rep=.4 sh_mix=.25 p_depth=.2 p_dest=1 p_rate=.5 fx_space=.25 ped_mode=0" },
        { "Round Bass",   "o1_freq=-12st o2_freq=-12st o2_saw=0 o2_pulse=1 o2_pw=.4 f_cut=320Hz f_res=.25 f_env=.6 f_d=.25s f_s=.1 a_a=.003s a_d=.4s a_s=.85 a_r=.1s m_drive=.35 m_drift=.15 d_on=1 d_time=.2 d_rep=.1 d_wob=.5 d_mix=.12 p_tone=.5 fx_space=.04" },
        { "Glass Pluck", "f_cut=500Hz f_res=.3 f_env=.7 f_a=.002s f_d=.22s f_s=0 a_a=.002s a_d=.25s a_s=0 a_r=.2s mx_noise=.03 m_drift=.25 sh_on=1 sh_range=2 sh_pitch=1 sh_time=.45 sh_rep=.55 sh_mix=.4 d_on=1 d_time=.4 d_rep=.45 d_wave=1 d_mix=.25 gr_on=1 gr_size=.3 gr_dens=.6 gr_scat=.5 gr_pitch=3 gr_mix=.2 p_tone=.9 p_depth=.25 p_dest=2 p_rate=.45 fx_space=.4 ped_mode=2" },
        { "Tape Pad",     "o1_saw=0 o1_pulse=1 o1_pw=.5 o2_fine=12c m_drift=.4 f_cut=900Hz f_env=.2 f_a=1s f_d=1s f_s=.5 f_r=1.2s a_a=1s a_d=.8s a_s=.85 a_r=1.5s l_rate=.2 w_auto=.7 w_amt=.25 w_p1=1 w_f1=0 w_f2=0 w_filt=1 d_on=1 d_time=.62 d_rep=.5 d_wob=.7 d_wave=2 d_mix=.3 gr_on=1 gr_size=.8 gr_dens=.7 gr_scat=.5 gr_pitch=1 gr_mix=.35 p_tone=.6 p_depth=.35 p_dest=2 p_rate=.15 fx_space=.55 ped_mode=1" },
        { "Clav Funk",    "o1_saw=0 o1_pulse=1 o1_pw=.3 o2_saw=0 o2_pulse=1 o2_pw=.6 f_cut=1600Hz f_res=.3 f_env=.5 f_d=.12s f_s=.1 a_d=.15s a_s=0 a_r=.08s m_drive=.15 d_on=1 d_time=.3 d_rep=.3 d_wob=.3 d_mix=.2 sh_on=1 sh_range=1 sh_pitch=.9 sh_time=.2 sh_rep=.2 sh_mix=.15 fx_space=.1" },
        { "Leslie Organ", "o1_saw=0 o1_pulse=1 o2_saw=0 o2_pulse=1 o2_freq=-12st f_cut=4000Hz f_res=0 f_env=0 f_kbd=1 a_a=.005s a_s=1 a_r=.05s m_drift=.15 l_rate=.55 w_auto=.4 w_amt=.1 w_f1=1 w_f2=1 gr_on=1 gr_size=.9 gr_dens=.8 gr_scat=.1 gr_pitch=3 gr_mix=.15 m_drive=.2 fx_space=.5 ped_mode=1" },
        // ---------------- Bank 2: Hip-Hop
        { "Boom Sub Dust","o1_saw=0 o1_pulse=1 o1_freq=-12st o2_saw=0 o2_tri=1 o2_freq=-12st f_cut=250Hz f_res=.1 f_env=.2 a_d=.8s a_s=.9 a_r=.25s m_glide=.15 m_drive=.5 mx_noise=.02 d_on=1 d_time=.12 d_rep=.1 d_mix=.1 p_tone=.4 fx_space=.06" },
        { "G-Funk Whine", "o2_fine=3c m_drift=.3 f_cut=3500Hz f_res=.35 f_env=.1 m_glide=.5 a_a=.01s a_s=1 a_r=.12s l_rate=.6 l_delay=.4 w_auto=.35 w_amt=.2 w_f1=1 w_f2=1 d_on=1 d_time=.45 d_rep=.3 d_wob=.5 d_mix=.22 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.3 sh_rep=.25 sh_mix=.18 p_tone=.65 fx_space=.2 ped_mode=0" },
        { "Crypt Pad",    "o1_freq=-12st o2_fine=14c mx_noise=.05 m_drift=.5 f_cut=600Hz f_env=.15 f_a=2s f_s=.5 a_a=1.2s a_s=.9 a_r=2s l_rate=.18 w_auto=.8 w_amt=.3 w_filt=1 w_f1=0 w_f2=0 gr_on=1 gr_size=.9 gr_dens=.5 gr_scat=.7 gr_pitch=0 gr_dir=1 gr_mix=.45 sh_on=1 sh_range=0 sh_pitch=.5 sh_time=.6 sh_rep=.55 sh_mix=.3 sh_rampon=1 sh_ramp=.8 sh_sweep=1 p_tone=.5 p_depth=.4 p_dest=3 p_rate=.1 fx_space=.6 ped_mode=1" },
        { "Dusty Keys",   "o1_saw=0 o1_pulse=1 o1_pw=.4 o2_saw=0 o2_tri=1 o2_freq=12st mx_noise=.04 m_drift=.4 m_drive=.25 f_cut=1200Hz f_res=.1 f_env=.35 f_d=.3s f_s=.15 a_d=.8s a_s=.2 a_r=.4s d_on=1 d_time=.5 d_rep=.3 d_wob=.7 d_wave=2 d_mix=.28 gr_on=1 gr_size=.4 gr_dens=.5 gr_scat=.3 gr_pitch=1 gr_mix=.12 p_tone=.5 p_depth=.3 p_dest=2 p_rate=.2 fx_space=.3 ped_mode=0" },
        { "Choir Stab",   "o1_pulse=1 o1_pw=.45 m_drift=.3 f_cut=1400Hz f_res=.4 f_env=.3 f_d=.2s f_s=.5 a_a=.04s a_d=.25s a_s=.5 a_r=.3s sh_on=1 sh_range=1 sh_pitch=.9 sh_time=.3 sh_rep=.35 sh_mix=.35 gr_on=1 gr_size=.55 gr_dens=.7 gr_scat=.4 gr_pitch=2 gr_mix=.3 p_tone=.65 fx_space=.45 ped_mode=2" },
        { "Dirty Bap Bass","o1_freq=-12st o2_freq=-12st o2_fine=3c mx_noise=.02 f_cut=400Hz f_res=.3 f_env=.45 f_d=.18s f_s=.2 a_a=.003s a_s=.9 a_r=.08s m_drive=.5 m_drift=.2 p_tone=.45 fx_space=.04" },
        { "Horn Stab",    "o2_fine=6c m_drift=.3 m_drive=.3 f_cut=1100Hz f_res=.15 f_env=.6 f_a=.01s f_d=.15s f_s=.2 a_a=.01s a_d=.2s a_s=.5 a_r=.12s d_on=1 d_time=.45 d_rep=.3 d_mix=.2 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.1 sh_mix=.15 fx_space=.3" },
        { "Dread Drone",  "o1_freq=-24st o2_freq=-19st o2_saw=0 o2_tri=1 mx_noise=.1 m_drift=.6 m_drive=.3 f_cut=350Hz f_res=.4 f_a=3s f_s=.6 a_a=2s a_s=1 a_r=3s l_rate=.12 w_auto=.9 w_amt=.3 w_filt=1 w_f1=0 w_f2=0 d_on=1 d_time=.7 d_rep=.6 d_wob=.5 d_mix=.35 gr_on=1 gr_size=1 gr_dens=.8 gr_scat=.8 gr_pitch=0 gr_dir=2 gr_mix=.5 sh_on=1 sh_range=0 sh_pitch=.25 sh_time=.7 sh_rep=.5 sh_mix=.25 p_tone=.4 p_depth=.5 p_dest=1 p_rate=.08 fx_space=.7 ped_mode=1" },
        // ---------------- Bank 3: R&B / Neo-Soul
        { "Silk Pad",     "o1_saw=0 o1_pulse=1 o1_pw=.35 o2_fine=7c m_drift=.35 f_cut=1100Hz f_env=.1 f_a=.8s a_a=.7s a_s=.9 a_r=1.2s l_rate=.25 w_auto=.55 w_amt=.25 w_p1=1 w_p2=1 w_f1=0 w_f2=0 d_on=1 d_time=.5 d_rep=.2 d_wob=.5 d_mix=.2 gr_on=1 gr_size=.8 gr_dens=.6 gr_scat=.3 gr_pitch=2 gr_mix=.18 p_tone=.75 p_depth=.3 p_dest=0 p_rate=.2 fx_space=.5 ped_mode=1" },
        { "Rhodes Tines", "o1_saw=0 o1_pulse=1 mx_o1=.3 o2_saw=0 o2_tri=1 o2_freq=12st mx_o2=.8 pm_osc=.15 pm_f1=1 pm_filt=0 m_drift=.3 f_cut=1800Hz f_res=.08 f_env=.3 f_kbd=1 f_d=.5s f_s=.2 a_a=.004s a_d=1s a_s=.3 a_r=.5s w_auto=.4 w_amt=.15 w_p1=1 w_f1=0 w_f2=0 l_rate=.28 d_on=1 d_time=.4 d_rep=.3 d_wob=.7 d_mix=.2 p_tone=.7 fx_space=.3" },
        { "Soft Brass",   "o2_fine=6c m_drift=.3 f_cut=800Hz f_res=.08 f_env=.4 f_a=.18s f_d=.5s f_s=.5 a_a=.1s a_s=.9 a_r=.3s l_rate=.5 l_delay=.6 w_auto=.25 w_amt=.2 w_f1=1 w_f2=1 sh_on=1 sh_range=1 sh_pitch=.52 sh_time=.1 sh_mix=.25 fx_space=.4 ped_mode=2" },
        { "Slow Strings", "o2_fine=10c m_drift=.4 f_cut=2000Hz f_env=.1 a_a=.8s a_s=.9 a_r=1.2s l_rate=.3 w_auto=.5 w_amt=.25 w_f1=1 w_f2=1 w_filt=1 d_on=1 d_time=.6 d_rep=.2 d_wob=.4 d_mix=.2 gr_on=1 gr_size=.75 gr_dens=.6 gr_scat=.3 gr_pitch=3 gr_mix=.25 p_depth=.25 p_dest=3 p_rate=.15 fx_space=.5 ped_mode=1" },
        { "Glass Bell",   "o1_saw=0 o1_pulse=1 o2_saw=0 o2_tri=1 o2_freq=12st pm_osc=.4 pm_f1=1 pm_filt=0 m_drift=.3 f_cut=4000Hz f_env=.1 a_a=.002s a_d=1.5s a_s=0 a_r=1.2s sh_on=1 sh_range=2 sh_pitch=1 sh_time=.5 sh_rep=.6 sh_mix=.4 gr_on=1 gr_size=.35 gr_dens=.5 gr_scat=.6 gr_pitch=3 gr_mix=.2 p_tone=.9 p_depth=.3 p_dest=2 p_rate=.3 fx_space=.5 ped_mode=2" },
        { "Warm Bass",    "o1_freq=-12st o2_saw=0 o2_tri=1 o2_freq=-12st m_drive=.3 m_drift=.15 f_cut=450Hz f_env=.3 f_d=.3s f_s=.5 a_s=1 a_r=.15s p_tone=.5 fx_space=.05" },
        { "Smooth Lead",  "o2_fine=6c m_drift=.3 f_cut=2200Hz f_res=.2 f_env=.2 m_glide=.25 a_a=.02s a_s=1 a_r=.3s l_rate=.6 l_delay=.55 w_auto=.3 w_amt=.2 w_f1=1 w_f2=1 d_on=1 d_time=.4 d_rep=.3 d_wob=.5 d_mix=.2 sh_on=1 sh_range=1 sh_pitch=.9 sh_time=.5 sh_rep=.3 sh_mix=.12 p_tone=.7 fx_space=.3 ped_mode=0" },
        { "Velvet Chord", "o1_saw=0 o1_pulse=1 o1_pw=.4 o2_fine=8c m_drift=.35 f_cut=1300Hz f_env=.25 f_d=.6s f_s=.4 a_a=.05s a_d=.8s a_s=.7 a_r=.5s l_rate=.3 w_auto=.45 w_amt=.2 w_p1=1 w_f1=0 w_f2=0 gr_on=1 gr_size=.6 gr_dens=.5 gr_scat=.25 gr_pitch=2 gr_mix=.25 d_on=1 d_time=.45 d_rep=.25 d_wob=.5 d_mix=.15 p_depth=.2 p_dest=0 p_rate=.25 fx_space=.4 ped_mode=1" },
        // ---------------- Bank 4: Pop / 80s
        { "Big Brass",    "o2_fine=8c m_drift=.3 f_cut=1400Hz f_res=.15 f_env=.65 f_a=.08s f_d=.4s f_s=.4 a_a=.04s a_s=.9 a_r=.2s l_rate=.5 l_delay=.5 w_auto=.25 w_amt=.2 w_f1=1 w_f2=1 sh_on=1 sh_range=1 sh_pitch=.52 sh_time=.08 sh_mix=.3 d_on=1 d_time=.25 d_rep=.15 d_mix=.12 fx_space=.3 ped_mode=2" },
        { "Synthwave Pad","o2_fine=14c m_drift=.35 f_cut=1500Hz f_env=.1 f_a=.6s a_a=.6s a_s=.9 a_r=1.2s l_rate=.25 w_auto=.5 w_amt=.25 w_filt=1 w_f1=0 w_f2=0 d_on=1 d_time=.55 d_rep=.45 d_wave=1 d_mix=.3 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.55 sh_rep=.35 sh_mix=.15 p_depth=.3 p_dest=0 p_rate=.3 fx_space=.5 ped_mode=0" },
        { "Arp Pluck",    "o1_saw=0 o1_pulse=1 o1_pw=.3 f_cut=1200Hz f_res=.3 f_env=.6 f_a=.002s f_d=.13s f_s=0 a_a=.002s a_d=.16s a_s=0 a_r=.12s m_drift=.2 d_on=1 d_time=.5 d_rep=.4 d_mix=.3 gr_on=1 gr_size=.25 gr_dens=.6 gr_scat=.4 gr_pitch=3 gr_mix=.15 p_depth=.3 p_dest=1 p_rate=.45 fx_space=.3 ped_mode=0" },
        { "Stadium Lead", "o2_freq=12st o2_fine=5c m_drift=.3 m_drive=.25 f_cut=3000Hz f_res=.15 f_env=.2 m_glide=.1 a_s=1 a_r=.35s l_rate=.58 l_delay=.55 w_auto=.3 w_amt=.2 w_f1=1 w_f2=1 d_on=1 d_time=.5 d_rep=.3 d_mix=.25 sh_on=1 sh_range=2 sh_pitch=.5 sh_time=.2 sh_mix=.12 fx_space=.4 ped_mode=0" },
        { "Detune Stack", "o2_fine=25c m_drift=.5 f_cut=2000Hz f_env=.2 f_d=.8s f_s=.5 a_a=.01s a_s=.9 a_r=.3s l_rate=.3 w_auto=.35 w_amt=.2 w_p1=1 w_p2=1 w_f1=0 w_f2=0 o1_pulse=1 sh_on=1 sh_range=1 sh_pitch=.53 sh_time=.06 sh_mix=.4 fx_space=.2 ped_mode=2" },
        { "Pop Bass",     "o1_freq=-12st o2_freq=-12st o2_saw=0 o2_pulse=1 o2_pw=.45 f_cut=700Hz f_res=.2 f_env=.4 f_d=.2s f_s=.6 a_s=.9 a_r=.1s m_drive=.25 m_drift=.15 fx_space=.05" },
        { "Bell Keys",    "o1_saw=0 o1_pulse=1 o2_saw=0 o2_tri=1 o2_freq=12st pm_osc=.3 pm_f1=1 pm_filt=0 m_drift=.3 f_cut=3500Hz f_env=.15 a_a=.002s a_d=1.2s a_s=0 a_r=.8s sh_on=1 sh_range=2 sh_pitch=1 sh_time=.5 sh_rep=.5 sh_mix=.35 d_on=1 d_time=.35 d_rep=.3 d_mix=.15 p_tone=.85 p_depth=.2 p_dest=2 p_rate=.35 fx_space=.45 ped_mode=2" },
        { "Wide Strings", "o2_fine=10c m_drift=.4 f_cut=2200Hz f_env=.1 a_a=.5s a_s=.9 a_r=.8s l_rate=.3 w_auto=.5 w_amt=.25 w_p1=1 w_p2=1 w_f1=0 w_f2=0 o1_pulse=1 sh_on=1 sh_range=1 sh_pitch=.52 sh_time=.12 sh_mix=.4 gr_on=1 gr_size=.7 gr_dens=.6 gr_scat=.3 gr_pitch=1 gr_mix=.15 fx_space=.4 ped_mode=2" },
        // ---------------- Bank 5: Producer Tools (textures, risers, one-shots)
        { "808 Sub",      "o1_saw=0 mx_o1=0 o2_saw=0 o2_tri=1 o2_freq=-12st mx_o2=.9 f_cut=180Hz f_res=0 f_env=.15 f_kbd=0 f_d=.06s f_s=0 pm_env=.25 pm_f2=1 pm_filt=0 a_a=.001s a_d=1.2s a_s=0 a_r=.3s m_drive=.5 m_drift=0 fx_space=0" },
        { "Noise Riser",  "o1_saw=0 o2_saw=0 mx_o1=0 mx_o2=0 mx_noise=1 f_cut=.2 f_res=.4 f_env=.9 f_kbd=0 f_a=4s f_d=.1s f_s=1 a_a=3s a_s=1 a_r=1s gr_on=1 gr_size=.3 gr_dens=.9 gr_scat=.9 gr_pitch=3 gr_dir=2 gr_mix=.5 sh_on=1 sh_range=2 sh_pitch=1 sh_rampon=1 sh_ramp=.5 sh_sweep=0 sh_time=.3 sh_rep=.5 sh_mix=.4 p_depth=.5 p_dest=0 p_rate=.6 fx_space=.6 ped_mode=1" },
        { "Reese Bass",   "o1_freq=-12st o2_freq=-12st o2_fine=20c m_drift=.35 m_drive=.35 f_cut=500Hz f_res=.2 f_env=.15 a_s=1 a_r=.15s l_rate=.15 w_auto=.8 w_amt=.35 w_filt=1 w_f1=0 w_f2=0 d_on=1 d_time=.25 d_rep=.2 d_wob=.8 d_mix=.15 p_tone=.45" },
        { "Laser Zap",    "o1_sync=1 pm_env=.8 pm_f1=1 pm_f2=1 pm_filt=0 f_cut=5000Hz f_env=0 f_d=.1s f_s=0 a_a=.001s a_d=.3s a_s=0 a_r=.2s d_on=1 d_time=.4 d_rep=.55 d_mix=.35 sh_on=1 sh_range=0 sh_pitch=1 sh_time=.2 sh_rep=.6 sh_mix=.3 fx_space=.3 ped_mode=0" },
        { "Mono Pluck",   "o1_saw=0 o1_pulse=1 o2_fine=4c m_drift=.25 f_cut=1800Hz f_env=.4 f_d=.2s f_s=.5 m_glide=.3 a_s=.8 a_r=.2s sh_on=1 sh_range=1 sh_pitch=.9 sh_time=.38 sh_rep=.45 sh_mix=.4 d_on=1 d_time=.3 d_rep=.2 d_mix=.15 p_depth=.2 p_dest=1 p_rate=.5 fx_space=.3 ped_mode=2" },
        { "Vox Pad",      "o1_saw=0 o1_pulse=1 o1_pw=.3 o2_saw=0 o2_pulse=1 o2_pw=.7 o2_fine=8c mx_noise=.04 m_drift=.4 f_cut=1000Hz f_res=.5 f_env=.1 a_a=.8s a_s=.9 a_r=1.2s l_rate=.22 w_auto=.7 w_amt=.3 w_filt=1 w_p1=1 w_f1=0 w_f2=0 gr_on=1 gr_size=.65 gr_dens=.6 gr_scat=.35 gr_pitch=2 gr_mix=.4 p_depth=.3 p_dest=2 p_rate=.2 fx_space=.5 ped_mode=1" },
        { "Tape Keys",    "o1_saw=0 o1_pulse=1 o2_saw=0 o2_tri=1 o2_freq=12st mx_noise=.03 m_drift=.45 f_cut=1500Hz f_env=.3 f_d=.4s f_s=.2 a_d=.9s a_s=.2 a_r=.4s d_on=1 d_time=.35 d_rep=.35 d_wob=.9 d_wave=2 d_mix=.38 gr_on=1 gr_size=.5 gr_dens=.4 gr_scat=.4 gr_pitch=0 gr_dir=1 gr_mix=.15 p_tone=.45 p_depth=.3 p_dest=1 p_rate=.2 fx_space=.35 ped_mode=0" },
        { "Shimmer Pad",  "o2_fine=10c m_drift=.4 f_cut=1500Hz f_env=.1 a_a=.9s a_s=.9 a_r=2s l_rate=.2 w_auto=.5 w_amt=.25 w_filt=1 w_f1=0 w_f2=0 d_on=1 d_time=.6 d_rep=.6 d_mix=.3 sh_on=1 sh_range=2 sh_pitch=1 sh_mix=.35 sh_time=.55 sh_rep=.6 gr_on=1 gr_size=.6 gr_dens=.7 gr_scat=.5 gr_pitch=3 gr_mix=.25 p_tone=.8 p_depth=.4 p_dest=3 p_rate=.12 fx_space=.6 ped_mode=2" },
    };
    return p;
}

inline const char* bankNames(int b)
{
    static const char* n[] = { "Classics", "Hip-Hop", "R&B / Soul", "Pop / 80s", "Producer" };
    return n[b];
}

inline juce::String factoryName(int slot) { return factoryPatches()[slot % 40].name; }

inline float timeToNorm(float sec) { return juce::jlimit(0.f, 1.f, std::log(sec / 0.002f) / std::log(3000.f)); }

inline std::map<juce::String, float> factoryValues(int slot)
{
    std::map<juce::String, float> m;
    for (auto& d : paramDefs())
        if (! isGlobalParam(d.id)) m[d.id] = d.def;

    juce::StringArray toks = juce::StringArray::fromTokens(factoryPatches()[slot % 40].spec, " ", "");
    for (auto& t : toks)
    {
        const int eq = t.indexOf("=");
        if (eq < 0) continue;
        const juce::String k = t.substring(0, eq), v = t.substring(eq + 1);
        float x = v.getFloatValue();
        if (v.endsWith("Hz")) x = juce::jlimit(0.f, 1.f, std::log2(x / 20.f) / 10.f);
        else if (v.endsWith("st")) x = juce::jlimit(0.f, 1.f, 0.5f + x / 48.f);
        else if (v.endsWith("c")) x = juce::jlimit(0.f, 1.f, 0.5f + x / 150.f);
        else if (v.endsWith("s")) x = timeToNorm(x);
        m[k] = x;
    }
    return m;
}
} // namespace hps
