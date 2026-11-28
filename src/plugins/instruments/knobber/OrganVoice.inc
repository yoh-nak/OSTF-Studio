// From SUPER KNOBBER ORGAN v1.0 (88f846408d43cc02).
Stereo Voice::process(double samplerate, const Parameters &p,
                      const Note &note) {
  Stereo result;

  double wdt = 0;

  double wp = 0;
  double sr = samplerate;
  double oldg = prevgate;
  double keyg = note.kgate > 0;
  double oldkeyg = prevkeygate;
  double keyfall = (!keyg) && (oldkeyg > 0);
  double keyrise = keyg && (oldkeyg == 0);
  prevkeygate = keyg;
  double pedalctl = max(p.sustain, note.pedal);
  double oldped = prevsustain;
  double pedalfall = (pedalctl <= 0.5) && (oldped > 0.5);
  prevsustain = pedalctl;
  double pva = pedalVoiceActive;
  if (keyrise)
    pva = 1;
  if (keyfall && (pedalctl <= 0.5))
    pva = 0;
  if (pedalfall && (!keyg))
    pva = 0;
  pedalVoiceActive = pva;
  double g = keyg || ((pedalctl > 0.5) && (pva > 0.5));
  double newnote = note.ktrig != prevtrig;
  prevtrig = note.ktrig;
  double rising = g && (oldg == 0);
  double falling = (!g) && (oldg > 0);
  prevgate = g;
  double monoLegato = p.mono_mode > 0.5;
  double envtrig =
      rising || ((p.env_retrig > 0.5) && newnote && keyg && !monoLegato);
  double vm = velm;
  if (envtrig)
    vm = clamp(note.kvel / 127, 0, 1);
  velm = vm;
  double vscale = 1 - clamp(p.vel_amp * 0.01, 0, 1) * (1 - vm);
  double vf_oct = (vm - 0.5) * 4 * clamp(p.vel_filter * 0.01, 0, 1);
  double sc = 1 - exp(-1 / (0.004 * sr));
  double sl = 1 - exp(-1 / (0.008 * sr));
  double cs = csm + (p.cutoff - csm) * sc;
  csm = cs;
  double rs = rsm + (p.reso - rsm) * sc;
  rsm = rs;
  double ds = drvsm + (p.drive - drvsm) * sc;
  drvsm = ds;
  double l1 = l1sm + (p.o1_lvl - l1sm) * sl;
  l1sm = l1;
  double l2 = l2sm + (p.o2_lvl - l2sm) * sl;
  l2sm = l2;
  double l3 = l3sm + (p.o3_lvl - l3sm) * sl;
  l3sm = l3;
  double nzl = nzsm + (p.nz_lvl - nzsm) * sl;
  nzsm = nzl;
  double subl = subsm + (p.sub_lvl - subsm) * sl;
  subsm = subl;
  double ringl = ringsm + (p.ring_lvl - ringsm) * sl;
  ringsm = ringl;
  double fbl = fbsm + (p.fb_lvl - fbsm) * sl;
  fbsm = fbl;
  double sats = satsm + (p.sat - satsm) * sl;
  satsm = sats;
  double vols = volsm + (p.volume - volsm) * sl;
  volsm = vols;
  double cur = nn;
  if (started == 0)
    cur = note.knote;
  started = 1;
  double gtime = p.glide * 0.001;
  if ((p.porta_on > 0.5) && (gtime > 0.0005))
    cur = cur + (note.knote - cur) * (1 - exp(-1 / (gtime * sr)));
  else
    cur = note.knote;
  nn = cur;
  double pe = penv;
  double pst = pstage;
  if (envtrig) {
    if (p.penv_attack <= 0.1) {
      pe = 1;
      pst = 2;
    } else {
      pe = 0;
      pst = 1;
    }
  }
  if (pst == 1) {
    double pac = 1 - exp(-5 / (max(p.penv_attack, 0.1) * 0.001 * sr));
    pe = pe + (1 - pe) * pac;
    if (pe >= 0.995) {
      pe = 1;
      pst = 2;
    }
  } else if (pst == 2) {
    pe = pe * exp(-5 / (max(p.penv_decay, 1) * 0.001 * sr));
    if (pe < 0.00001) {
      pe = 0;
      pst = 0;
    }
  }
  penv = pe;
  pstage = pst;
  double ne = nenv;
  double nst = nstage;
  if (envtrig) {
    if (p.noise_env_attack <= 0.1) {
      ne = 1;
      nst = 2;
    } else {
      ne = 0;
      nst = 1;
    }
  }
  if (nst == 1) {
    double nac = 1 - exp(-5 / (max(p.noise_env_attack, 0.1) * 0.001 * sr));
    ne = ne + (1 - ne) * nac;
    if (ne >= 0.995) {
      ne = 1;
      nst = 2;
    }
  } else if (nst == 2) {
    ne = ne * exp(-5 / (max(p.noise_env_decay, 1) * 0.001 * sr));
    if (ne < 0.00001) {
      ne = 0;
      nst = 0;
    }
  }
  nenv = ne;
  nstage = nst;
  double fe = fenv;
  double fst = fstage;
  if (envtrig)
    fst = 1;
  else if (g == 0 && fst > 0 && fst < 4)
    fst = 4;
  double fsus = clamp(p.fs * 0.01, 0, 1);
  if (fst == 1) {
    if (p.fa <= 0.1) {
      fe = 1;
      fst = 2;
    } else {
      double fac = 1 - exp(-5 / (max(p.fa, 0.1) * 0.001 * sr));
      fe = fe + (1 - fe) * fac;
      if (fe >= 0.995) {
        fe = 1;
        fst = 2;
      }
    }
  } else if (fst == 2) {
    double fdc = 1 - exp(-5 / (max(p.fd, 1) * 0.001 * sr));
    fe = fe + (fsus - fe) * fdc;
    if (abs(fe - fsus) < 0.0005) {
      fe = fsus;
      fst = 3;
    }
  } else if (fst == 3)
    fe = fsus;
  else if (fst == 4) {
    double frc = 1 - exp(-5 / (max(p.fr, 1) * 0.001 * sr));
    fe = fe + (0 - fe) * frc;
    if (fe < 0.00001) {
      fe = 0;
      fst = 0;
    }
  }
  fenv = fe;
  fstage = fst;
  double fshape = pow(2, (50 - clamp(p.fcurve, 0, 100)) / 50);
  double feout = pow(clamp(fe, 0, 1), fshape);
  double ve = venv;
  double vst = vstage;
  if (envtrig)
    vst = 1;
  else if (g == 0 && vst > 0 && vst < 4)
    vst = 4;
  double vsus = clamp(p.vs * 0.01, 0, 1);
  if (vst == 1) {
    if (p.va <= 0.1) {
      ve = 1;
      vst = 2;
    } else {
      double vac = 1 - exp(-5 / (max(p.va, 0.1) * 0.001 * sr));
      ve = ve + (1 - ve) * vac;
      if (ve >= 0.995) {
        ve = 1;
        vst = 2;
      }
    }
  } else if (vst == 2) {
    double vdc = 1 - exp(-5 / (max(p.vd, 1) * 0.001 * sr));
    ve = ve + (vsus - ve) * vdc;
    if (abs(ve - vsus) < 0.0005) {
      ve = vsus;
      vst = 3;
    }
  } else if (vst == 3)
    ve = vsus;
  else if (vst == 4) {
    double vrc = 1 - exp(-5 / (max(p.vr, 1) * 0.001 * sr));
    ve = ve + (0 - ve) * vrc;
    if (ve < 0.00001) {
      ve = 0;
      vst = 0;
    }
  }
  venv = ve;
  vstage = vst;
  double ashape = pow(2, (50 - clamp(p.acurve, 0, 100)) / 50);
  double veout = pow(clamp(ve, 0, 1), ashape);
  if (envtrig && p.lfo_retrig > 0.5)
    lph = 0;
  double lp = lph;
  double lnext = lp + p.lfo_rate / sr;
  double sh = shv;
  if (lnext >= 1) {
    lnext = lnext - 1;
    sh = noise();
  }
  lph = lnext;
  shv = sh;
  double lfo = sh;
  if (p.lfo_wave < 0.5)
    lfo = 1 - 4 * abs(lp - 0.5);
  else if (p.lfo_wave < 1.5)
    lfo = lp < 0.5 ? 1 : -1;
  else if (p.lfo_wave < 2.5)
    lfo = 2 * lp - 1;
  double lf = lfenv;
  if (envtrig)
    lf = 0;
  if (p.lfo_fade <= 0.1)
    lf = 1;
  else
    lf = lf + (1 - lf) * (1 - exp(-5 / (max(p.lfo_fade, 1) * 0.001 * sr)));
  lfenv = lf;
  double mw = clamp(note.kwheel, 0, 1);
  double mwdep = clamp(p.mw_depth, 0, 200);
  double mwvib = lfo * mw * mwdep * 0.015;
  double mwfilter = lfo * mw * mwdep * 0.0025;
  double wheelboost = 1 + mw * mwdep * 0.006;
  double pmod = lfo * p.lfo_pitch * lf + mwvib;
  double fmv = lfo * p.lfo_filter * wheelboost * lf + mwfilter;
  double pwm1 = lfo * p.lfo_pw1 * 0.0045 * wheelboost * lf;
  double pwm2 = lfo * p.lfo_pw2 * 0.0045 * wheelboost * lf;
  double pwm3 = lfo * p.lfo_pw3 * 0.0045 * wheelboost * lf;
  double amdepth = clamp(p.lfo_amp * 0.01 * wheelboost * lf, 0, 1);
  double amod = 1 - amdepth * 0.5 * (1 - lfo);
  double kk = 0.00004;
  double nd1 = d1 + (noise() - d1) * kk;
  double nd2 = d2 + (noise() - d2) * kk;
  double nd3 = d3 + (noise() - d3) * kk;
  d1 = nd1;
  d2 = nd2;
  d3 = nd3;
  double dsemi = p.drift * 0.01;
  double base = cur + clamp(p.tune_coarse, -24, 24) +
                clamp(p.tune_fine, -100, 100) * 0.01 +
                note.kbend * clamp(p.bend_range, 1, 24) + pmod +
                pe * p.penv_amt;
  double rst = envtrig && (p.phase_retrig > 0.5);
  double p2 = rst ? 0.33 : ph2;
  double slopsemi = clamp(p.osc_slop, 0, 30) * 0.01;
  double n2 = base + p.o2_oct * 12 + p.o2_freq + nd2 * dsemi - slopsemi * 0.31;
  double dt2 = clamp(mtof(n2) / sr, 0.0000001, 0.45);
  double osc2 =
      vosc(p2, dt2, clamp(p.o2_wave, 0, 1), clamp(p.o2_pw + pwm2, 0.05, 0.95));
  double p1 = rst ? 0 : ph1;
  double n1 = base + p.o1_oct * 12 + p.o1_freq + nd1 * dsemi + slopsemi * 0.17 +
              osc2 * p.xmod_amt;
  double dt1 = clamp(mtof(n1) / sr, 0.0000001, 0.45);
  double osc1 =
      vosc(p1, dt1, clamp(p.o1_wave, 0, 1), clamp(p.o1_pw + pwm1, 0.05, 0.95));
  double sswideL = 0;
  double sswideR = 0;
  double sstack = 0;
  double jpbody = 0;
  double jpedge = 0;
  if (p.saw_mix > 0.001) {
    double ssd = clamp(p.saw_detune, 0, 50) * 0.01;
    double svsel = clamp(p.saw_voices, 0, 3);
    double sscenter = vosc(p1, dt1, 0.5, 0.5);
    double ssv1 = 0;
    double ssv2 = 0;
    double ssv3 = 0;
    double ssv4 = 0;
    double ssv5 = 0;
    double ssv6 = 0;
    if (svsel >= 0.5) {
      double ssp1 = ssph1;
      double ssd1 = clamp(mtof(n1 - ssd) / sr, 0.0000001, 0.45);
      ssv1 = vosc(ssp1, ssd1, 0.5, 0.5);
      ssph1 = wrap(ssp1 + ssd1, 0, 1);
      double ssp6 = ssph6;
      double ssd6 = clamp(mtof(n1 + ssd) / sr, 0.0000001, 0.45);
      ssv6 = vosc(ssp6, ssd6, 0.5, 0.5);
      ssph6 = wrap(ssp6 + ssd6, 0, 1);
    }
    if (svsel >= 1.5) {
      double ssp2 = ssph2;
      double ssd2 = clamp(mtof(n1 - ssd * 0.62) / sr, 0.0000001, 0.45);
      ssv2 = vosc(ssp2, ssd2, 0.5, 0.5);
      ssph2 = wrap(ssp2 + ssd2, 0, 1);
      double ssp5 = ssph5;
      double ssd5 = clamp(mtof(n1 + ssd * 0.62) / sr, 0.0000001, 0.45);
      ssv5 = vosc(ssp5, ssd5, 0.5, 0.5);
      ssph5 = wrap(ssp5 + ssd5, 0, 1);
    }
    if (svsel >= 2.5) {
      double ssp3 = ssph3;
      double ssd3 = clamp(mtof(n1 - ssd * 0.28) / sr, 0.0000001, 0.45);
      ssv3 = vosc(ssp3, ssd3, 0.5, 0.5);
      ssph3 = wrap(ssp3 + ssd3, 0, 1);
      double ssp4 = ssph4;
      double ssd4 = clamp(mtof(n1 + ssd * 0.28) / sr, 0.0000001, 0.45);
      ssv4 = vosc(ssp4, ssd4, 0.5, 0.5);
      ssph4 = wrap(ssp4 + ssd4, 0, 1);
    }
    double swsum = sscenter * 1.42;
    double swden = 1.42;
    if (svsel >= 0.5) {
      swsum = swsum + (ssv1 + ssv6) * 0.86;
      swden = swden + 1.72;
    }
    if (svsel >= 1.5) {
      swsum = swsum + (ssv2 + ssv5) * 0.78;
      swden = swden + 1.56;
    }
    if (svsel >= 2.5) {
      swsum = swsum + (ssv3 + ssv4) * 0.70;
      swden = swden + 1.40;
    }
    sstack = swsum * (0.44 + 0.34 / sqrt(max(1.42, swden)));
    double sshard = clamp(p.ss_hard, 0, 100) * 0.01;
    jpbody = clamp(p.jp_body, 0, 100) * 0.01;
    jpedge = clamp(p.jp_edge, 0, 100) * 0.01;
    double ssglue = clamp(p.ss_glue, 0, 100) * 0.01;
    double ssctr = clamp(p.ss_center, 0, 100) * 0.01;
    double ssub = clamp(p.ss_sub, 0, 100) * 0.01;
    double ssdrive = 1.05 + sshard * 5.6 + jpedge * 2.2;
    double sscore = tanh(sstack * ssdrive) * (1.02 + sshard * 0.42);
    sstack =
        mix(sstack, sscore, clamp(0.18 + sshard * 0.82 + ssglue * 0.18, 0, 1));
    sstack = sstack * (1.02 + ssctr * 0.38) + sscenter * ssctr * 0.52;
    double ssbodyL = 0;
    double ssbodyR = 0;
    double ssairL = 0;
    double ssairR = 0;
    if (jpbody > 0.001) {
      double sbpL = ssbodyphL;
      double sbpR = ssbodyphR;
      double sbsemi = 0.025 + 0.16 * jpbody;
      double sbdL = clamp(mtof(n1 - sbsemi) / sr, 0.0000001, 0.45);
      double sbdR = clamp(mtof(n1 + sbsemi) / sr, 0.0000001, 0.45);
      ssbodyL = vosc(sbpL, sbdL, 0.5, 0.5);
      ssbodyR = vosc(sbpR, sbdR, 0.5, 0.5);
      ssbodyphL = wrap(sbpL + sbdL, 0, 1);
      ssbodyphR = wrap(sbpR + sbdR, 0, 1);
      sstack = sstack + (ssbodyL + ssbodyR) * 0.20 * jpbody;
    }
    if (jpedge > 0.001) {
      double sapL = ssairphL;
      double sapR = ssairphR;
      double sadL = clamp(mtof(n1 + 12 - 0.08) / sr, 0.0000001, 0.45);
      double sadR = clamp(mtof(n1 + 12 + 0.08) / sr, 0.0000001, 0.45);
      ssairL = vosc(sapL, sadL, 0.5, 0.5);
      ssairR = vosc(sapR, sadR, 0.5, 0.5);
      ssairphL = wrap(sapL + sadL, 0, 1);
      ssairphR = wrap(sapR + sadR, 0, 1);
      sstack = sstack + (ssairL + ssairR) * 0.035 * jpedge;
    }
    if (p.ss_sub > 0.001) {
      double ssp0 = sssubph;
      double ssdt0 = clamp(mtof(n1 - 12) / sr, 0.0000001, 0.45);
      double ssv0 = vosc(ssp0, ssdt0, 0.5, 0.5);
      sssubph = wrap(ssp0 + ssdt0, 0, 1);
      sstack = sstack + ssv0 * ssub * (0.12 + 0.30 * jpbody);
    }
    double sg = 1 + ssglue * 4.6;
    sstack =
        mix(sstack, tanh(sstack * sg) * (1 + ssglue * 0.26), ssglue * 0.90);
    osc1 = mix(osc1, sstack, clamp(p.saw_mix * 0.01, 0, 1));
    sswideL = (sscenter * 1.42 + ssv1 * 0.96 + ssv2 * 0.86 + ssv3 * 0.76 +
               ssbodyL * jpbody * 0.52 + ssairL * jpedge * 0.12) *
              0.36;
    sswideR = (sscenter * 1.42 + ssv6 * 0.96 + ssv5 * 0.86 + ssv4 * 0.76 +
               ssbodyR * jpbody * 0.52 + ssairR * jpedge * 0.12) *
              0.36;
    sswideL = mix(sswideL, tanh(sswideL * (1 + sshard * 4.0 + jpedge * 1.5)),
                  clamp(sshard * 0.86 + ssglue * 0.20, 0, 1));
    sswideR = mix(sswideR, tanh(sswideR * (1 + sshard * 4.0 + jpedge * 1.5)),
                  clamp(sshard * 0.86 + ssglue * 0.20, 0, 1));
  }
  double bf = mtof(base);
  double fmout = 0;
  if (p.fm_mix > 0.001) {
    double fmb = fmbodyenv;
    double fmt = fmtineenv;
    double fme = fmenv2;
    if (envtrig) {
      fmb = 1;
      fmt = 1;
      fme = 1;
    }
    double bodydec = max(p.fm_decay * 2.15, 220);
    double tinedec = max(p.fm_decay * 0.34, 48);
    fmb = fmb * exp(-1 / (bodydec * 0.001 * sr));
    fmt = fmt * exp(-1 / (tinedec * 0.001 * sr));
    fme = fme * exp(-1 / (max(p.fm_decay, 40) * 0.001 * sr));
    fmbodyenv = fmb;
    fmtineenv = fmt;
    fmenv2 = fme;
    double fmp = fmph;
    double fmcp = fmcarph;
    double fmcp2 = fmcar2ph;
    double frat = clamp(p.fm_ratio, 0.25, 8);
    double fmdt = clamp(bf * frat / sr, 0.0000001, 0.45);
    double fmcdt = clamp(bf / sr, 0.0000001, 0.45);
    double fm2dt = clamp((bf * 1.00125) / sr, 0.0000001, 0.45);
    double fbamt = clamp(p.fm_feedback, 0, 100) * 0.0065;
    double velbright = 0.26 + 1.04 * vm;
    double idx = clamp(p.fm_index, 0, 12) * velbright;
    double op6 = sin(2 * pi * wrap(fmp * (7.00 * frat), 0, 1) + fmfbh * fbamt);
    double op5 =
        sin(2 * pi * wrap(fmp * (3.50 * frat), 0, 1) + op6 * idx * 0.18 * fmt);
    double op4 =
        sin(2 * pi * wrap(fmp * (1.00 * frat), 0, 1) + op5 * idx * 0.30 * fmt);
    double op3 =
        sin(2 * pi * wrap(fmp * (0.50 * frat), 0, 1) + op6 * idx * 0.10 * fmb);
    fmfbh = op6;
    double body1 = sin(2 * pi * fmcp + op4 * idx * 0.25 * fmb);
    double body2 = sin(2 * pi * fmcp2 + op3 * idx * 0.18 * fmb);
    double tine1 =
        sin(2 * pi * wrap(fmcp * 2.000, 0, 1) + op5 * idx * 0.68 * fmt);
    double tine2 =
        sin(2 * pi * wrap(fmcp2 * 3.000, 0, 1) + op6 * idx * 0.34 * fmt);
    double bell1 =
        sin(2 * pi * wrap(fmcp * 4.010, 0, 1) + op6 * idx * 0.31 * fmt);
    double bell2 =
        sin(2 * pi * wrap(fmcp2 * 7.000, 0, 1) + op5 * idx * 0.16 * fmt);
    double tinebal = 0.06 + 0.50 * clamp(p.hammer, 0, 100) * 0.01;
    double bodymix = (body1 * 0.70 + body2 * 0.24);
    double tinemix =
        (tine1 * tinebal + tine2 * 0.10 + bell1 * 0.042 + bell2 * 0.018);
    double fmraw = (bodymix + tinemix) * 0.92;
    double fmae = clamp(p.fm_amp_env, 0, 100) * 0.01;
    double fmclean = fmraw * 0.58 * fme;
    double fmsustain = tanh(fmraw);
    fmout = mix(fmsustain, fmclean, fmae) * (0.88 + 0.22 * vm);
    fmph = wrap(fmp + fmdt, 0, 1);
    fmcarph = wrap(fmcp + fmcdt, 0, 1);
    fmcar2ph = wrap(fmcp2 + fm2dt, 0, 1);
  }
  double orgout = 0;
  double orgside = 0;
  if (p.organ_mix > 0.001) {
    double o32 = org32ph;
    double o16 = org16ph;
    double o8 = org8ph;
    double o4 = org4ph;
    double o53 = org53ph;
    double o223 = org223ph;
    double o2 = org2ph;
    double o135 = org135ph;
    double o113 = org113ph;
    double o1 = org1ph;
    double d32 = clamp((bf * 0.25) / sr, 0.0000001, 0.45);
    double d16 = clamp((bf * 0.5) / sr, 0.0000001, 0.45);
    double d8 = clamp(bf / sr, 0.0000001, 0.45);
    double d4 = clamp((bf * 2) / sr, 0.0000001, 0.45);
    double d53 = clamp((bf * 1.5) / sr, 0.0000001, 0.45);
    double d223 = clamp((bf * 3) / sr, 0.0000001, 0.45);
    double d2org = clamp((bf * 4) / sr, 0.0000001, 0.45);
    double d135 = clamp((bf * 5) / sr, 0.0000001, 0.45);
    double d113 = clamp((bf * 6) / sr, 0.0000001, 0.45);
    d1 = clamp((bf * 8) / sr, 0.0000001, 0.45);
    org32ph = wrap(o32 + d32, 0, 1);
    org16ph = wrap(o16 + d16, 0, 1);
    org8ph = wrap(o8 + d8, 0, 1);
    org4ph = wrap(o4 + d4, 0, 1);
    org53ph = wrap(o53 + d53, 0, 1);
    org223ph = wrap(o223 + d223, 0, 1);
    org2ph = wrap(o2 + d2org, 0, 1);
    org135ph = wrap(o135 + d135, 0, 1);
    org113ph = wrap(o113 + d113, 0, 1);
    org1ph = wrap(o1 + d1, 0, 1);
    double db16 = clamp(p.draw16, 0, 100) * 0.01;
    double db8 = clamp(p.draw8, 0, 100) * 0.01;
    double db4 = clamp(p.draw4, 0, 100) * 0.01;
    double db53 = clamp(p.draw53, 0, 100) * 0.01;
    double db223 = clamp(p.draw223, 0, 100) * 0.01;
    double db2 = clamp(p.draw2, 0, 100) * 0.01;
    double db135 = clamp(p.draw135, 0, 100) * 0.01;
    double db113 = clamp(p.draw113, 0, 100) * 0.01;
    double db1 = clamp(p.draw1, 0, 100) * 0.01;
    double ramt = clamp(p.rotary, 0, 100) * 0.01;
    double rspd = clamp(p.organ_rot_speed, 0, 100) * 0.01;
    double rwid = clamp(p.organ_rot_width, 0, 100) * 0.01;
    double rdrv = clamp(p.organ_rot_drive, 0, 100) * 0.01;
    double rp = rotph;
    double rspeed = 0.32 + rspd * 6.70;
    rotph = wrap(rp + rspeed / sr, 0, 1);
    double rslow = sin(2 * pi * rp);
    double rfast = sin(4 * pi * rp + 0.91);
    double orgrpm = (rslow * 0.00145 + rfast * 0.00070) * ramt;
    double twsum = sin(2 * pi * (o16 + orgrpm * 0.50)) * db16 +
                   sin(2 * pi * (o8 + orgrpm * 1.00)) * db8 +
                   sin(2 * pi * (o53 + orgrpm * 1.50)) * db53 +
                   sin(2 * pi * (o4 + orgrpm * 2.00)) * db4 +
                   sin(2 * pi * (o223 + orgrpm * 3.00)) * db223 +
                   sin(2 * pi * (o2 + orgrpm * 4.00)) * db2 +
                   sin(2 * pi * (o135 + orgrpm * 5.00)) * db135 +
                   sin(2 * pi * (o113 + orgrpm * 6.00)) * db113 +
                   sin(2 * pi * (o1 + orgrpm * 8.00)) * db1;
    double leakamt = clamp(p.organ_leakage, 0, 100) * 0.01;
    double foldsig = sin(4 * pi * o8) * db8 * 0.10 +
                     sin(6 * pi * o8) * db4 * 0.07 +
                     sin(10 * pi * o8) * db135 * 0.05;
    double leaksig = (sin(2 * pi * o16) * 0.22 + sin(6 * pi * o8) * 0.18 +
                      sin(14 * pi * o8) * 0.11 + sin(18 * pi * o8) * 0.07) *
                     leakamt;
    twsum = twsum + foldsig + leaksig * 0.22 + noise() * leakamt * 0.0012;
    double dbsum = db16 + db8 + db53 + db4 + db223 + db2 + db135 + db113 + db1;
    double orgnorm = sqrt(max(1.0, dbsum * 0.72));
    double orgraw = twsum / orgnorm;
    double reedamt = clamp(p.organ_reed, 0, 100) * 0.01;
    double reedwave = (sin(2 * pi * o8) + 0.82 * sin(6 * pi * o8) +
                       0.48 * sin(10 * pi * o8) + 0.28 * sin(14 * pi * o8) +
                       0.16 * sin(18 * pi * o8) + 0.09 * sin(22 * pi * o8)) /
                      2.83;
    reedwave =
        tanh((reedwave + 0.10 * sin(4 * pi * o8)) * (1.45 + reedamt * 3.0));
    orgraw = mix(orgraw, reedwave, reedamt * 0.86);
    double pipeamt = clamp(p.organ_pipe_mix, 0, 100) * 0.01;
    double pipesz = clamp(p.organ_pipe_size, 0, 100) * 0.01;
    double pipefund = sin(2 * pi * o32) * db16 * (0.18 + 0.62 * pipesz) +
                      sin(2 * pi * o16) * db16 * (0.46 + 0.20 * pipesz) +
                      sin(2 * pi * o8) * db8 * 0.72 +
                      sin(2 * pi * o4) * db4 * (0.42 - 0.10 * pipesz);
    double pipemix = sin(2 * pi * o53) * db53 * 0.30 +
                     sin(2 * pi * o223) * db223 * (0.34 - 0.12 * pipesz) +
                     sin(2 * pi * o2) * db2 * (0.28 - 0.10 * pipesz) +
                     sin(2 * pi * o135) * db135 * (0.20 - 0.08 * pipesz) +
                     sin(2 * pi * o113) * db113 * (0.16 - 0.06 * pipesz) +
                     sin(2 * pi * o1) * db1 * (0.12 - 0.05 * pipesz);
    double pipewave = tanh((pipefund + pipemix + noise() * 0.0020) * 1.05);
    orgraw = orgraw * (1 - pipeamt * 0.62) + pipewave * pipeamt * 1.04;
    double ope = orgpercenv;
    double oce = orgclickenv;
    if (envtrig) {
      ope = 1;
      oce = 1;
    }
    ope = ope * exp(-1 / (0.22 * sr));
    oce = oce * exp(-1 / (0.0075 * sr));
    orgpercenv = ope;
    orgclickenv = oce;
    double percsig = (sin(2 * pi * o223) * 0.78 + sin(2 * pi * o135) * 0.32 +
                      sin(2 * pi * o2) * 0.16) *
                     ope * clamp(p.organ_perc, 0, 100) * 0.0105;
    double clicksigorg = (noise() * 0.78 + sin(2 * pi * o1) * 0.22) * oce *
                         clamp(p.organ_click, 0, 100) * 0.0042;
    double rtrem = 1 - ramt * 0.22 + rslow * ramt * 0.15 + rfast * ramt * 0.075;
    double rcolor = 1 + rfast * ramt * 0.34 + rslow * ramt * 0.08;
    double odrive =
        1.10 + reedamt * 0.62 + clamp(p.drive, 0, 10) * 0.055 + rdrv * 1.75;
    double orgcore = tanh((orgraw * rcolor + percsig + clicksigorg) * odrive);
    orgout = orgcore * rtrem * (0.94 + 0.12 * db8 + pipeamt * 0.06);
    orgside = orgcore * (rslow * 0.20 + rfast * 0.105) * ramt * rwid;
  }
  double wtout = 0;
  if (p.wt_mix > 0.001) {
    wp = wtph;
    wdt = clamp(bf / sr, 0.0000001, 0.45);
    double wpos = clamp(p.wt_pos * 0.01 + lfo * p.wt_lfo * 0.005 * lf +
                            (feout - 0.5) * p.wt_env * 0.005 +
                            (clamp(note.ktimbre, 0, 1) - 0.5) * 0.18,
                        0, 1);
    double ww = clamp(p.wt_warp, 0, 100) * 0.0012;
    double wpp = wrap(wp + sin(2 * pi * wp) * ww, 0, 1);
    double ws1 = sin(2 * pi * wpp);
    double ws2 = (sin(2 * pi * wpp) + 0.33 * sin(6 * pi * wpp) +
                  0.20 * sin(10 * pi * wpp)) /
                 1.53;
    double ws3 = (sin(2 * pi * wpp) + 0.55 * sin(4 * pi * wpp) +
                  0.25 * sin(8 * pi * wpp)) /
                 1.80;
    double ws4 = (sin(2 * pi * wpp) + 0.50 * sin(4 * pi * wpp) +
                  0.33 * sin(6 * pi * wpp) + 0.25 * sin(8 * pi * wpp) +
                  0.20 * sin(10 * pi * wpp)) /
                 2.28;
    wtout = ws1;
    if (wpos < 0.333333)
      wtout = mix(ws1, ws2, wpos * 3);
    else if (wpos < 0.666666)
      wtout = mix(ws2, ws3, (wpos - 0.333333) * 3);
    else
      wtout = mix(ws3, ws4, (wpos - 0.666666) * 3);
    wtph = wrap(wp + wdt, 0, 1);
  }
  double p3 = rst ? 0.66 : ph3;
  double n3 = base + p.o3_oct * 12 + p.o3_freq + nd3 * dsemi + slopsemi * 0.47;
  double dt3 = clamp(mtof(n3) / sr, 0.0000001, 0.45);
  double osc3 =
      vosc(p3, dt3, clamp(p.o3_wave, 0, 1), clamp(p.o3_pw + pwm3, 0.05, 0.95));
  double nph1 = p1 + dt1;
  double wrapped1 = nph1 >= 1;
  ph1 = wrap(nph1, 0, 1);
  double ph2next = wrap(p2 + dt2, 0, 1);
  if (p.sync_amt > 0.5 && wrapped1)
    ph2next = 0;
  ph2 = ph2next;
  ph3 = wrap(p3 + dt3, 0, 1);
  double ps = rst ? 0 : phsub;
  double dts = clamp(mtof(base + p.o1_oct * 12 - 12) / sr, 0.0000001, 0.45);
  double subosc = vosc(ps, dts, 0.8, 0.5);
  phsub = wrap(ps + dts, 0, 1);
  double ring = osc1 * osc2;
  double nr = noise();
  double nc = clamp(p.noise_color, -100, 100) * 0.01;
  double na = abs(nc);
  double nfc = 12000;
  if (nc < 0)
    nfc = 12000 * pow(800.0 / 12000.0, na);
  else
    nfc = 80 * pow(5000.0 / 80.0, na);
  double ncoef = 1 - exp(-2 * pi * nfc / sr);
  double nlp = noiselp + (nr - noiselp) * ncoef;
  noiselp = nlp;
  double ncol = nr;
  if (nc < 0)
    ncol = mix(nr, nlp, na);
  else
    ncol = mix(nr, nr - nlp, na);
  double nea = clamp(p.noise_env_amt * 0.01, 0, 1);
  double namp = nzl * ((1 - nea) + nea * ne);
  double plL = 0;
  double plR = 0;
  if (p.pluck_mix > 0.001) {
    double ple = plenv;
    if (envtrig)
      ple = 1;
    double pdmp = clamp(p.pluck_damp, 0, 100) * 0.01;
    double pdec = 0.08 + 4.9 * (1 - pdmp) * (1 - pdmp);
    ple = ple * exp(-1 / (max(0.045, pdec) * sr));
    if (g == 0)
      ple = ple * exp(-1 / (max(0.035, p.vr * 0.001) * sr));
    plenv = ple;
    double ppL = plphL;
    double ppR = plphR;
    double pdt = clamp(bf / sr, 0.0000001, 0.45);
    double pdtR = clamp(bf * 1.0007 / sr, 0.0000001, 0.45);
    plphL = wrap(ppL + pdt, 0, 1);
    plphR = wrap(ppR + pdtR, 0, 1);
    double ppos = 0.06 + 0.88 * clamp(p.pluck_pos, 0, 100) * 0.01;
    double pbr = clamp(p.pluck_bright, 0, 100) * 0.01;
    double pbz = clamp(p.pluck_buzz, 0, 100) * 0.01;
    double a1 = abs(sin(pi * ppos));
    double a2 = abs(sin(2 * pi * ppos));
    double a3 = abs(sin(3 * pi * ppos));
    double a4 = abs(sin(4 * pi * ppos));
    double a5 = abs(sin(5 * pi * ppos));
    double a7 = abs(sin(7 * pi * ppos));
    double plrawL = sin(2 * pi * ppL) * a1 +
                    sin(4 * pi * ppL) * a2 * (0.30 + 0.34 * pbr) +
                    sin(6 * pi * ppL) * a3 * (0.16 + 0.30 * pbr) +
                    sin(8 * pi * ppL) * a4 * (0.07 + 0.24 * pbr) +
                    sin(10 * pi * ppL) * a5 * (0.03 + 0.18 * pbr) +
                    sin(14 * pi * ppL) * a7 * (0.01 + 0.13 * pbr + 0.15 * pbz);
    double plrawR = sin(2 * pi * ppR) * a1 +
                    sin(4 * pi * ppR) * a2 * (0.29 + 0.32 * pbr) +
                    sin(6 * pi * ppR) * a3 * (0.17 + 0.28 * pbr) +
                    sin(8 * pi * ppR) * a4 * (0.06 + 0.23 * pbr) +
                    sin(10 * pi * ppR) * a5 * (0.035 + 0.16 * pbr) +
                    sin(14 * pi * ppR) * a7 * (0.01 + 0.12 * pbr + 0.14 * pbz);
    double pnorm = 1.0 + a2 * (0.30 + 0.34 * pbr) + a3 * (0.16 + 0.30 * pbr) +
                   a4 * (0.07 + 0.24 * pbr) + a5 * (0.03 + 0.18 * pbr) +
                   a7 * (0.01 + 0.13 * pbr + 0.15 * pbz);
    plrawL = plrawL / max(0.85, pnorm);
    plrawR = plrawR / max(0.85, pnorm);
    double pfc = 520 + bf * (1.0 + 2.8 * pbr) + 8200 * pbr;
    double pcoef = 1 - exp(-2 * pi * min(pfc, sr * 0.34) / sr);
    double pbl = plbodyL + (plrawL - plbodyL) * pcoef;
    double pbrs = plbodyR + (plrawR - plbodyR) * pcoef;
    plbodyL = pbl;
    plbodyR = pbrs;
    double pattack = ncol * clamp(p.pluck_bright, 0, 100) * 0.0023 * ple *
                     (0.45 + 0.72 * vm);
    double pm = clamp(p.pluck_mix, 0, 100) * 0.01;
    plL = (pbl * (1 + pbz * 0.18) + pattack) * ple * pm * 0.92 *
          (0.50 + 0.55 * vm);
    plR = (pbrs * (1 + pbz * 0.18) - pattack * 0.34) * ple * pm * 0.92 *
          (0.50 + 0.55 * vm);
  }
  double windSig = 0;
  if (p.wind_mix > 0.001) {
    double ppModel = floor(clamp(p.pipe_model, 0, 10) + 0.5);
    double ppPressure = clamp(note.kpressure, 0, 1);
    double ppTimbre = clamp(note.ktimbre, 0, 1);
    double ppGate = clamp(veout * vscale, 0, 1);
    if (ppModel < 0.5) {
      double rwReed = clamp(p.wind_reed, 0, 100) * 0.01;
      double rwForm = clamp(p.wind_formant, 0, 100) * 0.01;
      double rwBreath = clamp(p.wind_breath, 0, 100) * 0.01;
      double rwAir = clamp(p.wind_air, 0, 100) * 0.01;
      double rwVib = clamp(p.wind_vibrato, 0, 100) * 0.01;
      double rmType = floor(clamp(p.reed_model, 0, 2) + 0.5);
      double rmAcc = clamp(1 - abs(rmType - 0), 0, 1);
      double rmHar = clamp(1 - abs(rmType - 1), 0, 1);
      double rmOrg = clamp(1 - abs(rmType - 2), 0, 1);
      double rmPress = clamp(p.reed_pressure, 0, 100) * 0.01;
      double rmCouple = clamp(p.reed_coupling, 0, 100) * 0.01;
      double rmChamber = clamp(p.reed_chamber, 0, 100) * 0.01;
      double rmTrem = clamp(p.reed_tremolo, 0, 100) * 0.01;
      double rwPressure = clamp(rmPress * 0.72 + ppPressure * 0.52, 0, 1);
      double rwTimbre = ppTimbre;
      double rwTimbShift = (rwTimbre - 0.5) * 0.20;
      double rwReedX = clamp(rwReed + rwPressure * 0.22, 0, 1);
      double rwFormX =
          clamp(rwForm + rwTimbShift + (rmHar * 0.035 - rmOrg * 0.025), 0, 1);
      wp = windph;
      double wf = bf * pow(2, (lfo * rwVib * (0.12 + 0.08 * rwPressure)) / 12);
      wdt = clamp(wf / sr, 0.0000001, 0.45);
      windph = wrap(wp + wdt, 0, 1);
      double rp2 = reedph2;
      double rp3 = reedph3;
      double rdCents = rmAcc * (1.5 + 13.5 * rmCouple + 7.0 * rmTrem) +
                       rmOrg * (0.25 + 2.2 * rmCouple) + rmHar * 0.18;
      reedph2 = wrap(rp2 + wdt * pow(2, rdCents / 1200), 0, 1);
      reedph3 = wrap(rp3 + wdt * pow(2, -rdCents / 1200), 0, 1);
      double rwBT = clamp(p.bore_tone, 0, 100) * 0.01;
      double rwBF = clamp(p.bore_formant, 0, 100) * 0.01;
      double rwBQ = clamp(p.bore_q, 0, 100) * 0.01;
      double rwBE = clamp(p.bore_edge, 0, 100) * 0.01;
      double rwOdd = clamp((0.46 - rwBE) * 2.0 + (rwBT - 0.24) * 0.90, 0, 1);
      double rwNasal =
          clamp((rwFormX - 0.64) * 2.25 + (rwBE - 0.68) * 1.35, 0, 1);
      double rwLow =
          clamp((0.47 - rwFormX) * 1.85 + (0.38 - rwBT) * 0.85, 0, 1);
      double rwSax =
          clamp(1 - rwOdd * 0.62 - rwNasal * 0.68 - rwLow * 0.32, 0, 1);
      double rwH1 = 0.72 + rwLow * 0.62 + rwOdd * 0.20 - rwNasal * 0.24;
      double rwH2 = 0.18 + rwSax * 0.48 + rwNasal * 0.62 - rwOdd * 0.16;
      double rwH3 = 0.18 + rwOdd * 0.68 + rwSax * 0.28 + rwNasal * 0.40;
      double rwH4 = 0.06 + rwSax * 0.30 + rwNasal * 0.48 - rwOdd * 0.04;
      double rwH5 = 0.07 + rwOdd * 0.42 + rwNasal * 0.34 + rwSax * 0.16;
      double rwH6 = 0.025 + rwNasal * 0.28 + rwSax * 0.12;
      double rwH7 = 0.018 + rwOdd * 0.24 + rwNasal * 0.16;
      double rwH8 = 0.008 + rwNasal * 0.14 + rwSax * 0.055;
      double rwSrc1 = sin(2 * pi * wp) * rwH1 +
                      sin(4 * pi * wp) * rwH2 * rwReedX +
                      sin(6 * pi * wp) * rwH3 * rwReedX +
                      sin(8 * pi * wp) * rwH4 * rwReedX +
                      sin(10 * pi * wp) * rwH5 * rwReedX +
                      sin(12 * pi * wp) * rwH6 * rwReedX +
                      sin(14 * pi * wp) * rwH7 * rwReedX +
                      sin(16 * pi * wp) * rwH8 * rwReedX;
      double rwSrc2 = sin(2 * pi * rp2) * rwH1 +
                      sin(4 * pi * rp2) * rwH2 * rwReedX +
                      sin(6 * pi * rp2) * rwH3 * rwReedX +
                      sin(8 * pi * rp2) * rwH4 * rwReedX +
                      sin(10 * pi * rp2) * rwH5 * rwReedX;
      double rwSrc3 = sin(2 * pi * rp3) * rwH1 +
                      sin(4 * pi * rp3) * rwH2 * rwReedX +
                      sin(6 * pi * rp3) * rwH3 * rwReedX +
                      sin(8 * pi * rp3) * rwH4 * rwReedX +
                      sin(10 * pi * rp3) * rwH5 * rwReedX;
      double rwAccBank = (rwSrc1 + rwSrc2 * (0.22 + 0.48 * rmCouple) +
                          rwSrc3 * (0.12 + 0.36 * rmCouple)) /
                         (1.34 + 0.84 * rmCouple);
      double rwHarBank = rwSrc1 + rwSrc2 * 0.045 * rmCouple;
      double rwOrgBank = (rwSrc1 + rwSrc2 * (0.10 + 0.24 * rmCouple)) /
                         (1.10 + 0.24 * rmCouple);
      double rwSrc = rwAccBank * rmAcc + rwHarBank * rmHar + rwOrgBank * rmOrg;
      double rwSat = 0.84 + rwReedX * 0.68 + rwNasal * 0.25 + rmHar * 0.10;
      double rwRaw = tanh(rwSrc * rwSat);
      double rwChShift = pow(2, (0.52 - rmChamber) * 0.72);
      double rwFc1 =
          (180 + rwFormX * 3650 + rwBT * 950 + feout * (180 + 720 * rwReedX)) *
          rwChShift;
      double rwFc2 =
          (620 + rwFormX * 4200 + rwBF * 1900 + feout * (260 + 900 * rwReedX)) *
          rwChShift;
      double rwC1 = 1 - exp(-2 * pi * min(rwFc1, sr * 0.31) / sr);
      double rwC2 = 1 - exp(-2 * pi * min(rwFc2, sr * 0.40) / sr);
      double rwLp1 = windlp1 + (rwRaw - windlp1) * rwC1;
      windlp1 = rwLp1;
      double rwLp2 = windlp2 + (rwRaw - windlp2) * rwC2;
      windlp2 = rwLp2;
      double rwBand = rwLp2 - rwLp1;
      double rwHigh = rwRaw - rwLp2;
      double rwFundW = 0.54 + rwLow * 0.62 + rwOdd * 0.18;
      double rwBandW = 0.62 + rwSax * 0.55 + rwNasal * 0.88 + rwBF * 0.28;
      double rwHighW = 0.06 + rwBE * 0.42 + rwNasal * 0.32;
      double rwNoise = ncol *
                       (0.0015 + rwBreath * (0.018 + 0.026 * rmHar) +
                        rwAir * (0.010 + 0.022 * rmHar) + rwPressure * 0.009) *
                       (0.30 + 0.70 * feout) * ppGate;
      double rwBodyFc = 180 + rmChamber * 620 + rmOrg * 180;
      double rwBodyC = 1 - exp(-2 * pi * min(rwBodyFc, sr * 0.18) / sr);
      double rwBody = reedbodylp + (rwRaw - reedbodylp) * rwBodyC;
      reedbodylp = rwBody;
      double rtp = reedtremph;
      reedtremph = wrap(rtp + (3.2 + 2.8 * rmTrem) / sr, 0, 1);
      double rwTremAM =
          1 + sin(2 * pi * rtp) * (rmTrem * (0.018 * rmAcc + 0.006 * rmOrg));
      double rwTone = (rwLp1 * rwFundW + rwBand * rwBandW + rwHigh * rwHighW +
                       rwRaw * (0.05 + 0.12 * rwReedX) +
                       rwBody * (0.06 + 0.22 * rmChamber) *
                           (rmAcc * 0.85 + rmOrg + rmHar * 0.32) +
                       rwNoise) *
                      rwTremAM;
      double rwExprGain = 0.84 + rwPressure * (0.30 + 0.10 * rmHar);
      windSig = tanh(rwTone * (0.86 + 0.24 * rwReedX)) *
                clamp(p.wind_mix, 0, 100) * 0.01 * 0.78 * rwExprGain * ppGate;
    }
    if ((ppModel >= 1) && (ppModel <= 8)) {
      double pbBreath = clamp(p.wind_breath, 0, 100) * 0.01;
      double pbAir = clamp(p.wind_air, 0, 100) * 0.01;
      double pbForm = clamp(p.wind_formant, 0, 100) * 0.01;
      double pbVib = clamp(p.wind_vibrato, 0, 100) * 0.01;
      double pbEdge = clamp(p.bore_edge, 0, 100) * 0.01;
      double pbBT = clamp(p.bore_tone, 0, 100) * 0.01;
      double pbBF = clamp(p.bore_formant, 0, 100) * 0.01;
      double pbQ = clamp(p.bore_q, 0, 100) * 0.01;
      double pbPress = ppPressure;
      double pbTimb = ppTimbre;
      double pbVel = clamp(vm, 0, 1);
      double pbRV = clamp(note.krelvel, 0, 1);
      double pmJet = clamp(p.pipe_jet_len, 0, 100) * 0.01;
      double pmEdge = clamp(p.pipe_edge_offset, 0, 100) * 0.01;
      double pmBody = clamp(p.pipe_body, 0, 100) * 0.01;
      double pmLoss = clamp(p.pipe_loss, 0, 100) * 0.01;
      double pmRefl = clamp(p.pipe_reflect, 0, 100) * 0.01;
      double pmRad = clamp(p.pipe_radiation, 0, 100) * 0.01;
      double pmAper = clamp(p.pipe_aperture, 0, 100) * 0.01;
      double pmOver = clamp(p.pipe_overblow, 0, 100) * 0.01;
      double pmCav = clamp(p.pipe_cavity, 0, 100) * 0.01;
      double pmCavQ = clamp(p.pipe_cavity_q, 0, 100) * 0.01;
      double pmTaper = clamp(p.pipe_taper, 0, 100) * 0.01;
      double pmRel = clamp(p.pipe_release, 0, 100) * 0.01;
      double pbEmb = clamp(pbEdge * 0.62 + pmEdge * 0.38 +
                               (pbTimb - 0.5) * (0.10 + 0.24 * pmAper),
                           0, 1);
      double pbAmp = pxPipeAmp;
      double pbAmpTarget = ppGate;
      double pbAtkC = 1 - exp(-1 / (0.007 * sr));
      double pbRelC = 1 - exp(-1 / (0.055 * sr));
      double pbAmpC = pbAtkC;
      if (pbAmpTarget < pbAmp)
        pbAmpC = pbRelC;
      pbAmp = pbAmp + (pbAmpTarget - pbAmp) * pbAmpC;
      pxPipeAmp = pbAmp;
      double pbBlowTarget = clamp(0.04 + pbBreath * 0.26 + pbVel * 0.16 +
                                      pbPress * 0.40 + (pmJet - 0.5) * 0.10,
                                  0, 1);
      if (!g)
        pbBlowTarget = 0;
      double pbBlow = pxBlowSm;
      double pbBlowUp = 1 - exp(-1 / (0.016 * sr));
      double pbBlowDn = 1 - exp(-1 / (0.060 * sr));
      double pbBlowC = pbBlowUp;
      if (pbBlowTarget < pbBlow)
        pbBlowC = pbBlowDn;
      pbBlow = pbBlow + (pbBlowTarget - pbBlow) * pbBlowC;
      pxBlowSm = pbBlow;
      double pbPitchCents = (pbPress - 0.35) * 3.4 + (pbTimb - 0.5) * 1.4 +
                            (pbVel - 0.65) * 0.6 +
                            lfo * pbVib * (0.6 + 1.3 * pbPress);
      if (ppModel == 6)
        pbPitchCents = pbPitchCents + (pbTimb - 0.5) * (4.8 + 4.0 * pmAper) +
                       (pmTaper - 0.5) * 1.8;
      double pbHz = max(18, bf * pow(2, pbPitchCents / 1200));
      double pbA = pxAtk;
      if (envtrig)
        pbA = 1;
      double pbATime = 0.022 + 0.032 * (1 - pbVel);
      pbA = pbA * exp(-1 / (pbATime * sr));
      pxAtk = pbA;
      double pbRelTime = 0.120 + (1 - pbRV) * 0.300;
      if (ppModel == 6)
        pbRelTime = 0.075 + (1 - pbRV) * 0.095 + (1 - pmRel) * 0.040;
      double pbRT = pxRelTarget;
      if (falling)
        pbRT = 1;
      pbRT = pbRT * exp(-1 / (pbRelTime * sr));
      pxRelTarget = pbRT;
      double pbRel = pxRelEnv;
      double pbRelAtkSec = 0.040;
      if (ppModel == 6)
        pbRelAtkSec = 0.009 + (1 - pbRV) * 0.008 + (1 - pmRel) * 0.006;
      double pbRelAtkC = 1 - exp(-1 / (pbRelAtkSec * sr));
      pbRel = pbRel + (pbRT - pbRel) * pbRelAtkC;
      pxRelEnv = pbRel;
      double pbRelShape = pbRel * pbRel * (3 - 2 * pbRel);
      double pbNfc = 480 + pbEmb * 3000 + pbAir * 1300;
      double pbNc = 1 - exp(-2 * pi * min(pbNfc, sr * 0.34) / sr);
      double pbNlp = pxJetLP + (ncol - pxJetLP) * pbNc;
      pxJetLP = pbNlp;
      double pbNhi = ncol - pbNlp;
      double pbRelHpHz = 380 + pbRV * 520;
      if (ppModel == 6)
        pbRelHpHz = 360 + pbRV * 540 + pmRel * 180;
      double pbRelHpC = 1 - exp(-2 * pi * min(pbRelHpHz, sr * 0.22) / sr);
      double pbRelLo = pxRelLP + (ncol - pxRelLP) * pbRelHpC;
      pxRelLP = pbRelLo;
      double pbRelHP = ncol - pbRelLo;
      double pbRelTopHz = 2500 + pbRV * 1800;
      if (ppModel == 6)
        pbRelTopHz = 2600 + pbRV * 1600 + pmRel * 700;
      double pbRelTopC = 1 - exp(-2 * pi * min(pbRelTopHz, sr * 0.30) / sr);
      double pbRelBand = pxRelBandLP + (pbRelHP - pxRelBandLP) * pbRelTopC;
      pxRelBandLP = pbRelBand;
      double pbPh = windph;
      double pbDt = clamp(pbHz / sr, 0.0000001, 0.45);
      windph = wrap(pbPh + pbDt, 0, 1);
      double pcNote = clamp((note.knote - 67) / 32, 0, 1);
      double pbR1 = 1.00;
      double pbR2 = 1.996;
      double pbR3 = 2.989;
      double pbR4 = 3.976;
      double pbD1 = 0.94 - pcNote * 0.12;
      double pbD2 = 0.30 + pcNote * 0.22;
      double pbD3 = 0.105 + pcNote * 0.18;
      double pbD4 = 0.032 + pcNote * 0.105;
      double pbM1 = 0.74;
      double pbM2 = 0.26 + pcNote * 0.10;
      double pbM3 = 0.080 + pcNote * 0.075;
      double pbM4 = 0.022 + pcNote * 0.045;
      double pbTau = 0.021 + 0.028 * pbQ;
      double pbWGUse = 1;
      double pbWGSign = 1;
      double pbWGBlend = 0.13;
      double pbWGFb = clamp(0.948 + pbQ * 0.024, 0.93, 0.982);
      double pbWGCoef = 0.20;
      double pbNoiseLevel = 0.0055;
      double pbChiffLevel = 0.0090;
      double pbReleaseLevel = 0.0016;
      double pbBright = 0.54;
      double pbBodyGain = 0.82;
      if (ppModel == 2) {
        pbR1 = 1.00;
        pbR2 = 1.992 + (pmTaper - 0.5) * 0.020;
        pbR3 = 2.985 + (pmTaper - 0.5) * 0.034;
        pbR4 = 3.972 + (pmTaper - 0.5) * 0.052;
        pbD1 = 1.08 - clamp((note.knote - 60) / 36, 0, 1) * 0.16;
        pbD2 =
            0.12 + clamp((note.knote - 60) / 36, 0, 1) * 0.12 + pmEdge * 0.10;
        pbD3 = 0.030 + clamp((note.knote - 60) / 36, 0, 1) * 0.075 +
               pmEdge * 0.055;
        pbD4 =
            0.008 + clamp((note.knote - 60) / 36, 0, 1) * 0.032 + pmRad * 0.028;
        pbM1 = 0.86;
        pbM2 = 0.13 + pmBody * 0.08;
        pbM3 = 0.034 + pmBody * 0.045;
        pbM4 = 0.009 + pmBody * 0.022;
        pbTau = (0.038 + 0.048 * pbQ) * (1.12 - 0.52 * pmLoss);
        pbWGBlend = 0.03 + 0.09 * pmRefl;
        pbWGFb = clamp(0.18 + pmRefl * 0.38 - pmLoss * 0.12, 0.10, 0.58);
        pbWGCoef = 0.10 + pmBody * 0.14;
        pbNoiseLevel = 0.004 + pmAper * 0.010;
        pbChiffLevel = 0.002 + pmJet * 0.008;
        pbReleaseLevel = 0.0008 + pmRel * 0.0015;
        pbBright = 0.08 + pmRad * 0.18;
        pbBodyGain = 0.98 + pmBody * 0.10;
      } else if (ppModel == 3) {
        pbR1 = 1.00;
        pbR2 = 2.00;
        pbR3 = 3.00;
        pbR4 = 4.00;
        pbD1 = 0.96;
        pbD2 = 0.38;
        pbD3 = 0.18;
        pbD4 = 0.070;
        pbM1 = 0.70;
        pbM2 = 0.30;
        pbM3 = 0.14;
        pbM4 = 0.055;
        pbTau = 0.036 + 0.046 * pbQ;
        pbWGBlend = 0.24;
        pbWGFb = clamp(0.971 + pbQ * 0.021, 0.96, 0.994);
        pbWGCoef = 0.34;
        pbNoiseLevel = 0.0035;
        pbChiffLevel = 0.018;
        pbReleaseLevel = 0.0015;
        pbBright = 0.28;
        pbBodyGain = 0.92;
      } else if (ppModel == 4) {
        pbR1 = 1.00;
        pbR2 = 3.00;
        pbR3 = 5.00;
        pbR4 = 7.00;
        pbD1 = 1.02;
        pbD2 = 0.18;
        pbD3 = 0.055;
        pbD4 = 0.015;
        pbM1 = 0.82;
        pbM2 = 0.16;
        pbM3 = 0.048;
        pbM4 = 0.014;
        pbTau = 0.040 + 0.050 * pbQ;
        pbWGUse = 1;
        pbWGSign = -1;
        pbWGBlend = 0.30;
        pbWGFb = clamp(0.966 + pbQ * 0.024, 0.95, 0.992);
        pbWGCoef = 0.18;
        pbNoiseLevel = 0.030;
        pbChiffLevel = 0.008;
        pbReleaseLevel = 0.0040;
        pbBright = 0.10;
        pbBodyGain = 0.98;
      } else if (ppModel == 5) {
        pbR1 = 1.00;
        pbR2 = 2.30;
        pbR3 = 3.64;
        pbR4 = 5.05;
        pbD1 = 1.18;
        pbD2 = 0.045;
        pbD3 = 0.010;
        pbD4 = 0.0025;
        pbM1 = 1.00;
        pbM2 = 0.035;
        pbM3 = 0.008;
        pbM4 = 0.002;
        pbTau = 0.060 + 0.070 * pbQ;
        pbWGUse = 0;
        pbWGBlend = 0;
        pbNoiseLevel = 0.040;
        pbChiffLevel = 0.004;
        pbReleaseLevel = 0.0040;
        pbBright = 0.03;
        pbBodyGain = 1.06;
      } else if (ppModel == 6) {
        pbR1 = 1.00;
        pbR2 = 2.00;
        pbR3 = 3.02;
        pbR4 = 4.04;
        pbD1 = 0.96;
        pbD2 = 0.28;
        pbD3 = 0.12;
        pbD4 = 0.050;
        pbM1 = 0.66;
        pbM2 = 0.20;
        pbM3 = 0.085;
        pbM4 = 0.035;
        pbTau = 0.032 + 0.041 * pbQ;
        pbWGUse = 1;
        pbWGSign = 1;
        pbWGBlend = 0.24;
        pbWGFb = clamp(0.957 + pbQ * 0.026, 0.945, 0.990);
        pbWGCoef = 0.17;
        pbNoiseLevel = 0.038;
        pbChiffLevel = 0.010;
        pbReleaseLevel = 0.005 + 0.005 * pbRV;
        pbBright = 0.18;
        pbBodyGain = 0.92;
      } else if (ppModel == 7) {
        pbR1 = 1.00;
        pbR2 = 2.00;
        pbR3 = 3.00;
        pbR4 = 4.00;
        pbD1 = 1.00;
        pbD2 = 0.080;
        pbD3 = 0.010;
        pbD4 = 0.002;
        pbM1 = 0.98;
        pbM2 = 0.060;
        pbM3 = 0.008;
        pbM4 = 0.0015;
        pbTau = 0.032 + 0.038 * pbQ;
        pbWGUse = 0;
        pbWGBlend = 0;
        pbNoiseLevel = 0.0010;
        pbChiffLevel = 0.0015;
        pbReleaseLevel = 0.0008;
        pbBright = 0.34;
        pbBodyGain = 0.96;
      } else if (ppModel == 8) {
        pbR1 = 1.00;
        pbR2 = 2.18;
        pbR3 = 3.46;
        pbR4 = 4.92;
        pbD1 = 1.10;
        pbD2 = 0.055;
        pbD3 = 0.012;
        pbD4 = 0.003;
        pbM1 = 0.96;
        pbM2 = 0.040;
        pbM3 = 0.010;
        pbM4 = 0.002;
        pbTau = 0.066 + 0.078 * pbQ;
        pbWGUse = 0;
        pbWGBlend = 0;
        pbNoiseLevel = 0.0015;
        pbChiffLevel = 0.0018;
        pbReleaseLevel = 0.0008;
        pbBright = 0.035;
        pbBodyGain = 1.04;
      }
      pbTau = pbTau * (1.42 - 0.82 * pmLoss) * (0.82 + 0.38 * pmCavQ);
      pbBodyGain = pbBodyGain * (0.72 + 0.56 * pmBody);
      pbWGBlend = clamp(pbWGBlend * (0.52 + 0.92 * pmRefl), 0, 0.92);
      pbWGFb =
          clamp(pbWGFb + (pmRefl - 0.5) * 0.028 - pmLoss * 0.018, 0.88, 0.995);
      pbNoiseLevel = pbNoiseLevel * (0.38 + 0.88 * pmJet);
      pbChiffLevel = pbChiffLevel * (0.42 + 1.02 * pmJet);
      pbReleaseLevel = pbReleaseLevel * (0.20 + 1.35 * pmRel);
      pbBright = clamp(pbBright * (0.50 + 1.00 * pmRad), 0, 1.20);
      if ((ppModel <= 4) || (ppModel == 6)) {
        pbR2 = pbR2 * (0.988 + 0.024 * pmTaper);
        pbR3 = pbR3 * (0.980 + 0.040 * pmTaper);
        pbR4 = pbR4 * (0.970 + 0.060 * pmTaper);
      }
      if ((ppModel == 5) || (ppModel == 8)) {
        pbR2 = pbR2 * (0.88 + 0.26 * pmCav);
        pbR3 = pbR3 * (0.84 + 0.34 * pmCav);
        pbTau = pbTau * (0.78 + 0.46 * pmCavQ);
      }
      pbD2 = pbD2 * (0.70 + 0.60 * pmEdge);
      pbD3 = pbD3 * (0.60 + 0.80 * pmEdge);
      pbD4 = pbD4 * (0.52 + 0.96 * pmEdge);

      double pcBreathLF = windlp2;
      double pcBreathCtl = pbPress;
      double pcBreathAttack = 0;
      double pcEmbDrift = 0;
      double pcBoreReturn = 0;
      double pcEdgeBias = 0;
      double ftBreathLF = windlp2;
      double ftBreathCtl = pbPress;
      double ftBreathAttack = 0;
      double ftEmbDrift = 0;
      double ftBoreReturn = 0;
      double ftEdgeBias = 0;
      double shBreathLF = windlp2;
      double shBreathCtl = pbPress;
      double shBreathAttack = 0;
      double shEmbDrift = 0;
      double shBoreReturn = 0;
      double shEdgeBias = 0;
      double pbShBand = 0;
      double ajActive = 0;
      double ajBreathLF = windlp2;
      double ajBreathCtl = pbPress;
      double ajBreathAttack = 0;
      double ajEmbDrift = 0;
      double ajBoreReturn = 0;
      double ajEdgeBias = 0;
      double ajRate0 = 4.0;
      double ajRateP = 4.0;
      double ajRateJ = 2.0;
      double ajAuto0 = 0.28;
      double ajAutoV = 0.46;
      double ajAutoJ = 0.10;
      double ajAutoA = 0.06;
      double ajDriftT = 0.035;
      double ajDriftN = 0.010;
      double ajDriftB = 0.012;
      double ajAttack0 = 0.26;
      double ajReg = 0.82;
      double ajOverAmt = 0.65;
      double ajJet0 = 3.50;
      double ajJetJ = 2.60;
      double ajJetB = 0.34;
      double ajJetE = 0.32;
      double ajRet1 = 0.48;
      double ajRet2 = -0.18;
      double ajRet3 = 0.08;
      double ajRet4 = -0.03;
      double ajEdgeScale = 0.60;
      double ajDrive0 = 0.96;
      double ajDriveE = 1.20;
      double ajDriveB = 0.34;
      double ajDirect = 0.18;
      double ajJetMix = 0.68;
      double ajReturnMix = 0.025;
      if (ppModel == 3) {
        ajActive = 1;
        ajRate0 = 5.0;
        ajRateP = 3.8;
        ajRateJ = 2.6;
        ajAuto0 = 0.33;
        ajAutoV = 0.43;
        ajAutoJ = 0.09;
        ajAutoA = 0.04;
        ajDriftT = 0.020;
        ajDriftN = 0.004;
        ajDriftB = 0.007;
        ajAttack0 = 0.20;
        ajReg = 0.82;
        ajOverAmt = 0.55;
        ajJet0 = 4.00;
        ajJetJ = 2.75;
        ajJetB = 0.30;
        ajJetE = 0.20;
        ajRet1 = 0.50;
        ajRet2 = -0.17;
        ajRet3 = 0.070;
        ajRet4 = -0.025;
        ajEdgeScale = 0.48;
        ajDrive0 = 0.98;
        ajDriveE = 1.10;
        ajDriveB = 0.28;
        ajDirect = 0.16;
        ajJetMix = 0.70;
        ajReturnMix = 0.020;
      } else if (ppModel == 4) {
        ajActive = 1;
        ajRate0 = 2.8;
        ajRateP = 3.5;
        ajRateJ = 1.8;
        ajAuto0 = 0.25;
        ajAutoV = 0.50;
        ajAutoJ = 0.12;
        ajAutoA = 0.09;
        ajDriftT = 0.055;
        ajDriftN = 0.018;
        ajDriftB = 0.022;
        ajAttack0 = 0.31;
        ajReg = 0.86;
        ajOverAmt = 0.40;
        ajJet0 = 3.00;
        ajJetJ = 2.30;
        ajJetB = 0.40;
        ajJetE = 0.48;
        ajRet1 = 0.54;
        ajRet2 = -0.15;
        ajRet3 = 0.055;
        ajRet4 = -0.020;
        ajEdgeScale = 0.74;
        ajDrive0 = 0.90;
        ajDriveE = 1.26;
        ajDriveB = 0.40;
        ajDirect = 0.13;
        ajJetMix = 0.73;
        ajReturnMix = 0.030;
      } else if (ppModel == 5) {
        ajActive = 1;
        ajRate0 = 2.4;
        ajRateP = 2.8;
        ajRateJ = 1.5;
        ajAuto0 = 0.24;
        ajAutoV = 0.49;
        ajAutoJ = 0.11;
        ajAutoA = 0.08;
        ajDriftT = 0.030;
        ajDriftN = 0.012;
        ajDriftB = 0.014;
        ajAttack0 = 0.28;
        ajReg = 0.95;
        ajOverAmt = 0.12;
        ajJet0 = 2.65;
        ajJetJ = 2.00;
        ajJetB = 0.38;
        ajJetE = 0.28;
        ajRet1 = 0.72;
        ajRet2 = -0.08;
        ajRet3 = 0.020;
        ajRet4 = -0.005;
        ajEdgeScale = 0.56;
        ajDrive0 = 0.86;
        ajDriveE = 1.10;
        ajDriveB = 0.34;
        ajDirect = 0.10;
        ajJetMix = 0.75;
        ajReturnMix = 0.045;
      } else if (ppModel == 7) {
        ajActive = 1;
        ajRate0 = 4.0;
        ajRateP = 4.5;
        ajRateJ = 2.0;
        ajAuto0 = 0.31;
        ajAutoV = 0.45;
        ajAutoJ = 0.08;
        ajAutoA = 0.04;
        ajDriftT = 0.075;
        ajDriftN = 0.006;
        ajDriftB = 0.015;
        ajAttack0 = 0.18;
        ajReg = 0.97;
        ajOverAmt = 0.08;
        ajJet0 = 3.35;
        ajJetJ = 2.20;
        ajJetB = 0.32;
        ajJetE = 0.36;
        ajRet1 = 0.74;
        ajRet2 = -0.07;
        ajRet3 = 0.015;
        ajRet4 = -0.004;
        ajEdgeScale = 0.44;
        ajDrive0 = 0.92;
        ajDriveE = 1.05;
        ajDriveB = 0.24;
        ajDirect = 0.08;
        ajJetMix = 0.78;
        ajReturnMix = 0.030;
      } else if (ppModel == 8) {
        ajActive = 1;
        ajRate0 = 4.4;
        ajRateP = 3.6;
        ajRateJ = 2.2;
        ajAuto0 = 0.32;
        ajAutoV = 0.44;
        ajAutoJ = 0.09;
        ajAutoA = 0.04;
        ajDriftT = 0.018;
        ajDriftN = 0.004;
        ajDriftB = 0.006;
        ajAttack0 = 0.20;
        ajReg = 0.90;
        ajOverAmt = 0.22;
        ajJet0 = 3.75;
        ajJetJ = 2.45;
        ajJetB = 0.30;
        ajJetE = 0.22;
        ajRet1 = 0.68;
        ajRet2 = -0.10;
        ajRet3 = 0.025;
        ajRet4 = -0.006;
        ajEdgeScale = 0.50;
        ajDrive0 = 0.94;
        ajDriveE = 1.10;
        ajDriveB = 0.28;
        ajDirect = 0.10;
        ajJetMix = 0.75;
        ajReturnMix = 0.035;
      }
      if (ajActive > 0.5) {
        double ajBreathHz = ajRate0 + ajRateP * pbPress + ajRateJ * pmJet;
        double ajBreathC = 1 - exp(-2 * pi * ajBreathHz / sr);
        ajBreathLF = windlp2 + (ncol - windlp2) * ajBreathC;
        windlp2 = ajBreathLF;
        double ajAutoBase = clamp(ajAuto0 + ajAutoV * pbVel + ajAutoJ * pmJet +
                                      ajAutoA * pmAper,
                                  0.10, 0.98);
        double ajAutoBreath =
            clamp(ajAutoBase * clamp(1 - pbA * 0.20, 0.80, 1) +
                      ajBreathLF * (0.008 + 0.014 * pmAper),
                  0.07, 1);
        double ajPressureWeight = clamp(pbPress * 1.7, 0, 1);
        ajBreathCtl = clamp(ajAutoBreath * (1 - ajPressureWeight) +
                                pbPress * ajPressureWeight,
                            0, 1);
        ajBreathAttack = clamp(pbA * (ajAttack0 + (1 - ajAttack0) * pbVel) *
                                   (0.56 + 0.44 * ajBreathCtl),
                               0, 1);
        ajEmbDrift = clamp((pbTimb - 0.5) * ajDriftT +
                               ajBreathLF * (ajDriftN + ajDriftN * pmAper) +
                               (ajBreathCtl - 0.5) * ajDriftB,
                           -0.16, 0.16);
      }
      if (ppModel == 1) {
        double pcBreathHz = 5.5 + 7.0 * pbPress + 3.5 * pmJet;
        double pcBreathC = 1 - exp(-2 * pi * pcBreathHz / sr);
        pcBreathLF = windlp2 + (ncol - windlp2) * pcBreathC;
        windlp2 = pcBreathLF;
        double pcAutoBase = clamp(
            0.34 + 0.44 * pbVel + 0.12 * pmJet + 0.05 * pmAper, 0.22, 0.96);
        double pcAutoSettle = clamp(1 - pbA * 0.18, 0.82, 1);
        double pcAutoBreath = clamp(pcAutoBase * pcAutoSettle +
                                        pcBreathLF * (0.007 + 0.010 * pmAper),
                                    0.12, 1);
        double pcPressureWeight = clamp(pbPress * 1.7, 0, 1);
        pcBreathCtl = clamp(pcAutoBreath * (1 - pcPressureWeight) +
                                pbPress * pcPressureWeight,
                            0, 1);
        pcBreathAttack = clamp(
            pbA * (0.24 + 0.76 * pbVel) * (0.62 + 0.38 * pcBreathCtl), 0, 1);
        pcEmbDrift = clamp((pbTimb - 0.5) * 0.040 +
                               pcBreathLF * (0.006 + 0.012 * pmAper) +
                               (pcBreathCtl - 0.5) * 0.012,
                           -0.075, 0.075);
      }
      if (ppModel == 2) {
        double ftBreathHz = 3.5 + 5.5 * pbPress + 2.5 * pmJet;
        double ftBreathC = 1 - exp(-2 * pi * ftBreathHz / sr);
        ftBreathLF = windlp2 + (ncol - windlp2) * ftBreathC;
        windlp2 = ftBreathLF;
        double ftAutoBase = clamp(
            0.28 + 0.46 * pbVel + 0.10 * pmJet + 0.06 * pmAper, 0.16, 0.92);
        double ftAutoSettle = clamp(1 - pbA * 0.24, 0.76, 1);
        double ftAutoBreath = clamp(ftAutoBase * ftAutoSettle +
                                        ftBreathLF * (0.010 + 0.016 * pmAper),
                                    0.08, 1);
        double ftPressureWeight = clamp(pbPress * 1.7, 0, 1);
        ftBreathCtl = clamp(ftAutoBreath * (1 - ftPressureWeight) +
                                pbPress * ftPressureWeight,
                            0, 1);
        ftBreathAttack = clamp(
            pbA * (0.28 + 0.72 * pbVel) * (0.55 + 0.45 * ftBreathCtl), 0, 1);
        ftEmbDrift = clamp((pbTimb - 0.5) * 0.055 +
                               ftBreathLF * (0.010 + 0.020 * pmAper) +
                               (ftBreathCtl - 0.5) * 0.018,
                           -0.10, 0.10);
      }
      if (ppModel == 6) {
        double shBreathHz = 2.2 + 4.2 * pbPress + 2.0 * pmJet;
        double shBreathC = 1 - exp(-2 * pi * shBreathHz / sr);
        shBreathLF = windlp2 + (ncol - windlp2) * shBreathC;
        windlp2 = shBreathLF;
        double shAutoBase = clamp(
            0.24 + 0.48 * pbVel + 0.13 * pmJet + 0.08 * pmAper, 0.14, 0.95);
        double shAutoSettle = clamp(1 - pbA * 0.20, 0.80, 1);
        double shAutoBreath = clamp(shAutoBase * shAutoSettle +
                                        shBreathLF * (0.016 + 0.026 * pmAper),
                                    0.07, 1);
        double shPressureWeight = clamp(pbPress * 1.7, 0, 1);
        shBreathCtl = clamp(shAutoBreath * (1 - shPressureWeight) +
                                pbPress * shPressureWeight,
                            0, 1);
        shBreathAttack = clamp(
            pbA * (0.34 + 0.66 * pbVel) * (0.50 + 0.50 * shBreathCtl), 0, 1);
        shEmbDrift = clamp((pbTimb - 0.5) * 0.110 +
                               shBreathLF * (0.024 + 0.040 * pmAper) +
                               (shBreathCtl - 0.5) * 0.030,
                           -0.18, 0.18);
      }
      double pbOver = clamp((pbPress + pbBreath * 0.12 + pbVel * 0.05 +
                             pbTimb * 0.04 - (0.76 - 0.28 * pmOver)) *
                                (1.05 + 1.15 * pmOver),
                            0, 1);
      pbD2 = pbD2 * (1 + 0.95 * pbOver);
      pbM2 = pbM2 * (1 + 0.65 * pbOver);
      pbD1 = pbD1 * (1 - 0.12 * pbOver);
      if (ajActive > 0.5) {
        double ajBreathOver = clamp((ajBreathCtl - (ajReg - 0.22 * pmOver)) *
                                        (1.35 + 1.90 * pmOver),
                                    0, 1);
        double ajOver = max(pbOver, ajBreathOver) * ajOverAmt;
        pbD1 = pbD1 * (1 - 0.12 * ajOver * pmOver);
        pbD2 = pbD2 * (1 + 0.70 * ajOver * pmOver);
        pbD3 = pbD3 * (1 + 0.34 * ajOver * pmOver);
      }
      if (ppModel == 1) {
        double pcRegThreshold = 0.76 - 0.26 * pmOver - pcNote * 0.08;
        double pcBreathOver = clamp(
            (pcBreathCtl - pcRegThreshold) * (1.65 + 2.25 * pmOver), 0, 1);
        double pcOver = max(pbOver, pcBreathOver);
        pbD1 = pbD1 * (1 - 0.18 * pcOver * pmOver);
        pbD2 = pbD2 * (1 + 1.02 * pcOver * pmOver);
        pbD3 = pbD3 * (1 + 0.74 * pcOver * pmOver);
        pbD4 = pbD4 * (1 + 0.38 * pcOver * pmOver);
      }
      if (ppModel == 2) {
        double ftRegThreshold = 0.84 - 0.30 * pmOver;
        double ftBreathOver =
            clamp((ftBreathCtl - ftRegThreshold) * (1.5 + 2.0 * pmOver), 0, 1);
        double ftOver = max(pbOver, ftBreathOver);
        pbD1 = pbD1 * (1 - 0.24 * ftOver * pmOver);
        pbD2 = pbD2 * (1 + 1.18 * ftOver * pmOver);
        pbD3 = pbD3 * (1 + 0.52 * ftOver * pmOver);
      }
      if (ppModel == 6) {
        double shRegThreshold = 0.78 - 0.28 * pmOver;
        double shBreathOver = clamp(
            (shBreathCtl - shRegThreshold) * (1.45 + 1.85 * pmOver), 0, 1);
        double shOver = max(pbOver, shBreathOver);
        pbD1 = pbD1 * (1 - 0.18 * shOver * pmOver);
        pbD2 = pbD2 * (1 + 0.92 * shOver * pmOver);
        pbD3 = pbD3 * (1 + 0.40 * shOver * pmOver);
      }
      double pbSpec = sin(2 * pi * pbPh) * pbD1 +
                      sin(2 * pi * wrap(pbPh * pbR2, 0, 1)) * pbD2 +
                      sin(2 * pi * wrap(pbPh * pbR3, 0, 1)) * pbD3 +
                      sin(2 * pi * wrap(pbPh * pbR4, 0, 1)) * pbD4;
      double pbExcNoise =
          pbNlp * (0.10 + 0.20 * pbAir) + pbNhi * (0.02 + 0.10 * pbEmb);
      double pbExc = pbSpec * (0.78 + 0.10 * pbBlow) +
                     pbExcNoise * (0.012 + 0.018 * pbBlow) +
                     pbNhi * pbA * pbChiffLevel * (0.4 + 0.6 * pbVel);
      double pbWGPeriod = clamp(sr / pbHz, 2, 8190);
      if (ppModel == 4)
        pbWGPeriod = clamp(sr / (2 * pbHz), 2, 8190);
      if (ajActive > 0.5)
        pbWGPeriod =
            clamp(sr / (pbHz * (ajJet0 + ajJetJ * pmJet + ajJetB * ajBreathCtl +
                                ajJetE * ajEmbDrift)),
                  2, 8190);
      if (ppModel == 1)
        pbWGPeriod =
            clamp(sr / (pbHz * (4.35 + 3.35 * pmJet + 0.42 * pcBreathCtl +
                                0.36 * pcEmbDrift)),
                  2, 8190);
      if (ppModel == 2)
        pbWGPeriod =
            clamp(sr / (pbHz * (3.55 + 3.05 * pmJet + 0.38 * ftBreathCtl +
                                0.42 * ftEmbDrift)),
                  2, 8190);
      if (ppModel == 6)
        pbWGPeriod =
            clamp(sr / (pbHz * (3.10 + 2.45 * pmJet + 0.36 * shBreathCtl +
                                0.55 * shEmbDrift)),
                  2, 8190);
      double pbWGRaw = pipeWG.read(pbWGPeriod);
      double pbWGF = pxWGDamp + (pbWGRaw - pxWGDamp) * pbWGCoef;
      pxWGDamp = pbWGF;
      double pbWGExc =
          pbExc * (0.006 + 0.020 * pbBlow) * (0.60 + 0.80 * pmJet) * pbAmp;
      if (ajActive > 0.5)
        pbWGExc =
            pbExc * (0.0025 + 0.012 * pbBlow) * (0.44 + 0.72 * pmJet) * pbAmp;
      if (ppModel == 1)
        pbWGExc =
            pbExc * (0.0025 + 0.011 * pbBlow) * (0.48 + 0.72 * pmJet) * pbAmp;
      if (ppModel == 2)
        pbWGExc =
            pbExc * (0.003 + 0.014 * pbBlow) * (0.45 + 0.70 * pmJet) * pbAmp;
      if (ppModel == 6)
        pbWGExc =
            pbExc * (0.004 + 0.016 * pbBlow) * (0.42 + 0.76 * pmJet) * pbAmp;
      if ((pbWGUse < 0.5) && (ajActive < 0.5))
        pbWGExc = 0;
      double pbWGFeedback = pbWGF * pbWGFb * pbWGSign;
      if (!g)
        pbWGFeedback = pbWGF * 0.64 * pbWGSign;
      if (pbWGUse < 0.5)
        pbWGFeedback = pbWGF * 0.30;
      pipeWG.write(pbWGExc + pbWGFeedback);
      if (ajActive > 0.5) {
        ajBoreReturn = tanh(pxR1a * ajRet1 + pxR2a * ajRet2 + pxR3a * ajRet3 +
                            pxR4a * ajRet4);
        ajEdgeBias = clamp(ajEmbDrift * (ajEdgeScale + 0.45 * pmEdge) +
                               ajBreathAttack * (0.006 + 0.018 * pmAper),
                           -0.18, 0.18);
        double ajJetDrive = ajDrive0 + ajDriveE * pmEdge +
                            ajDriveB * ajBreathCtl + 0.08 * ajBreathAttack;
        double ajJetMem =
            tanh((pbWGRaw * (0.50 + 0.20 * pmRefl) +
                  ajBoreReturn * (0.070 + 0.170 * pmRefl) +
                  pbExc * (0.055 + 0.090 * (1 - pmJet)) +
                  pbNlp * (0.0010 + 0.0045 * pmAper) + ajEdgeBias) *
                 ajJetDrive);
        pbExc = (pbExc * (ajDirect + 0.07 * (1 - pmJet)) +
                 ajJetMem * (ajJetMix + 0.14 * pmJet) +
                 ajBoreReturn * (ajReturnMix + 0.025 * pmRefl)) *
                (0.69 + 0.39 * ajBreathCtl);
      }
      if (ppModel == 1) {
        pcBoreReturn = tanh(pxR1a * 0.42 - pxR2a * (0.24 + 0.08 * pmTaper) +
                            pxR3a * (0.17 + 0.07 * pmRad) -
                            pxR4a * (0.080 + 0.025 * pcNote));
        pcEdgeBias = clamp(pcEmbDrift * (0.82 + 0.72 * pmEdge) +
                               pcBreathAttack * (0.006 + 0.018 * pmAper),
                           -0.13, 0.13);
        double pcJetDrive =
            1.04 + 1.42 * pmEdge + 0.40 * pcBreathCtl + 0.08 * pcBreathAttack;
        double pcJetMem =
            tanh((pbWGRaw * (0.50 + 0.20 * pmRefl) +
                  pcBoreReturn * (0.070 + 0.170 * pmRefl) +
                  pbExc * (0.060 + 0.090 * (1 - pmJet)) +
                  pbNlp * (0.0008 + 0.0035 * pmAper) + pcEdgeBias) *
                 pcJetDrive);
        pbExc = (pbExc * (0.15 + 0.08 * (1 - pmJet)) +
                 pcJetMem * (0.72 + 0.17 * pmJet) +
                 pcBoreReturn * (0.014 + 0.036 * pmRefl)) *
                (0.74 + 0.34 * pcBreathCtl);
      }
      if (ppModel == 2) {
        ftBoreReturn = tanh(pxR1a * 0.52 - pxR2a * (0.20 + 0.08 * pmTaper) +
                            pxR3a * (0.10 + 0.05 * pmRad) - pxR4a * 0.045);
        ftEdgeBias = clamp(ftEmbDrift * (0.70 + 0.55 * pmEdge) +
                               ftBreathAttack * (0.010 + 0.025 * pmAper),
                           -0.16, 0.16);
        double ftJetDrive =
            0.96 + 1.24 * pmEdge + 0.34 * ftBreathCtl + 0.10 * ftBreathAttack;
        double ftJetMem =
            tanh((pbWGRaw * (0.54 + 0.22 * pmRefl) +
                  ftBoreReturn * (0.075 + 0.165 * pmRefl) +
                  pbExc * (0.075 + 0.115 * (1 - pmJet)) +
                  pbNlp * (0.0012 + 0.0055 * pmAper) + ftEdgeBias) *
                 ftJetDrive);
        pbExc = (pbExc * (0.18 + 0.10 * (1 - pmJet)) +
                 ftJetMem * (0.69 + 0.19 * pmJet) +
                 ftBoreReturn * (0.018 + 0.040 * pmRefl)) *
                (0.70 + 0.38 * ftBreathCtl);
      }
      if (ppModel == 6) {
        shBoreReturn = tanh(pxR1a * 0.48 - pxR2a * (0.22 + 0.07 * pmTaper) +
                            pxR3a * (0.13 + 0.06 * pmRad) - pxR4a * 0.055);
        shEdgeBias = clamp(shEmbDrift * (0.90 + 0.62 * pmEdge) +
                               shBreathAttack * (0.018 + 0.038 * pmAper),
                           -0.22, 0.22);
        double shJetDrive =
            0.90 + 1.36 * pmEdge + 0.42 * shBreathCtl + 0.15 * shBreathAttack;
        double shJetMem =
            tanh((pbWGRaw * (0.50 + 0.23 * pmRefl) +
                  shBoreReturn * (0.090 + 0.180 * pmRefl) +
                  pbExc * (0.060 + 0.100 * (1 - pmJet)) +
                  pbNlp * (0.0018 + 0.0080 * pmAper) + shEdgeBias) *
                 shJetDrive);
        pbExc = (pbExc * (0.14 + 0.08 * (1 - pmJet)) +
                 shJetMem * (0.72 + 0.18 * pmJet) +
                 shBoreReturn * (0.024 + 0.050 * pmRefl)) *
                (0.67 + 0.43 * shBreathCtl);
      }
      double pbTau2 = pbTau * 0.76;
      double pbTau3 = pbTau * 0.56;
      double pbTau4 = pbTau * 0.44;
      double pbRR1 = exp(-1 / (max(0.006, pbTau) * sr));
      double pbRR2 = exp(-1 / (max(0.005, pbTau2) * sr));
      double pbRR3 = exp(-1 / (max(0.004, pbTau3) * sr));
      double pbRR4 = exp(-1 / (max(0.0035, pbTau4) * sr));
      double pbF1 = min(pbHz * pbR1, sr * 0.42);
      double pbF2 = min(pbHz * pbR2, sr * 0.42);
      double pbF3 = min(pbHz * pbR3, sr * 0.42);
      double pbF4 = min(pbHz * pbR4, sr * 0.42);
      double pbY1 = pbExc * (1 - pbRR1) * 1.8 +
                    2 * pbRR1 * cos(2 * pi * pbF1 / sr) * pxR1a -
                    pbRR1 * pbRR1 * pxR1b;
      pxR1b = pxR1a;
      pxR1a = pbY1;
      double pbY2 = pbExc * (1 - pbRR2) * 1.6 +
                    2 * pbRR2 * cos(2 * pi * pbF2 / sr) * pxR2a -
                    pbRR2 * pbRR2 * pxR2b;
      pxR2b = pxR2a;
      pxR2a = pbY2;
      double pbY3 = pbExc * (1 - pbRR3) * 1.4 +
                    2 * pbRR3 * cos(2 * pi * pbF3 / sr) * pxR3a -
                    pbRR3 * pbRR3 * pxR3b;
      pxR3b = pxR3a;
      pxR3a = pbY3;
      double pbY4 = pbExc * (1 - pbRR4) * 1.2 +
                    2 * pbRR4 * cos(2 * pi * pbF4 / sr) * pxR4a -
                    pbRR4 * pbRR4 * pxR4b;
      pxR4b = pxR4a;
      pxR4a = pbY4;
      double pbModes = pbY1 * pbM1 + pbY2 * pbM2 + pbY3 * pbM3 + pbY4 * pbM4;
      double pbCore = pbSpec * 0.58 + pbModes * 0.38 + pbWGRaw * pbWGBlend;
      if (ppModel == 1) {
        double pcUpper = clamp(0.96 + 0.22 * pcBreathCtl + 0.10 * pcNote +
                                   pcBreathLF * (0.004 + 0.009 * pcBreathCtl),
                               0.90, 1.24);
        double pcBody =
            (pbY1 * (0.48 + 0.08 * pmBody) +
             pbY2 * (0.32 + 0.10 * pcBreathCtl) +
             pbY3 * (0.15 + 0.10 * pcNote) + pbY4 * (0.060 + 0.070 * pcNote) +
             pbSpec * (0.040 + 0.025 * (1 - pmBody)) +
             pbWGRaw * (0.012 + 0.036 * pmRefl) +
             pcBoreReturn * (0.008 + 0.018 * pmRefl)) *
            pcUpper;
        double pcRad = ((pbY2 - pbY1) * (0.018 + 0.085 * pmRad) +
                        (pbY3 - pbY2) * (0.010 + 0.060 * pmRad) +
                        (pbY4 - pbY3) * (0.004 + 0.030 * pmRad)) *
                       (0.86 + 0.30 * pcBreathCtl + 0.16 * pcNote);
        double pcChiff = pbNhi * pcBreathAttack * (0.0007 + 0.0030 * pmAper) *
                         (0.40 + 0.60 * pbVel);
        double pcAir =
            pbNhi * (0.00012 + 0.00055 * pmAper) * (0.18 + 0.82 * pcBreathCtl);
        double pcMicro = clamp(1 + pcBreathLF * (0.004 + 0.007 * pmAper) +
                                   pcEmbDrift * (0.026 + 0.030 * pmEdge),
                               0.96, 1.04);
        pbCore = pcBody * pcMicro + pcRad + pcChiff + pcAir;
      }
      if (ppModel == 2) {
        double ftMicro = clamp(
            1 + ftBreathLF * (0.006 + 0.010 * ftBreathCtl + 0.008 * pmAper) +
                ftEmbDrift * (0.020 + 0.020 * pmEdge),
            0.95, 1.05);
        double ftUpper = clamp(0.90 + 0.20 * ftBreathCtl +
                                   ftBreathLF * (0.008 + 0.017 * ftBreathCtl) +
                                   ftBreathAttack * (0.018 + 0.030 * pmAper),
                               0.84, 1.15);
        double ftBodyGain = clamp(0.82 + 0.26 * ftBreathCtl, 0.80, 1.09);
        double ftBody = (pbModes * (0.68 + 0.17 * pmBody) * ftUpper +
                         pbSpec * (0.045 + 0.032 * (1 - pmBody)) +
                         pbWGRaw * (0.018 + 0.050 * pmRefl) +
                         ftBoreReturn * (0.010 + 0.022 * pmRefl)) *
                        ftBodyGain;
        double ftRad = (pbY2 - pbY1) * (0.010 + 0.074 * pmRad) *
                       (0.80 + 0.30 * ftBreathCtl) * (1 + 0.10 * ftEmbDrift);
        double ftChiff = pbNhi * ftBreathAttack * (0.0010 + 0.0050 * pmAper) *
                         (0.35 + 0.65 * pbVel);
        double ftAir =
            pbNhi * (0.00025 + 0.00115 * pmAper) * (0.18 + 0.82 * ftBreathCtl);
        pbCore = (ftBody * ftMicro) + ftRad + ftChiff + ftAir;
      }
      if (ppModel == 3) {
        double pbRecBody = pbModes * (0.70 + 0.14 * pmBody) +
                           pbSpec * (0.070 + 0.035 * (1 - pmBody)) +
                           pbWGRaw * (0.018 + 0.040 * pmRefl) +
                           ajBoreReturn * (0.010 + 0.022 * pmRefl);
        double pbRecRad = (pbY2 - pbY1) * (0.010 + 0.060 * pmRad) *
                          (0.84 + 0.24 * ajBreathCtl);
        double pbRecChiff = pbNhi * ajBreathAttack *
                            (0.0008 + 0.0040 * pmAper) * (0.45 + 0.55 * pbVel);
        pbCore = pbRecBody + pbRecRad + pbRecChiff;
      }
      if (ppModel == 4) {
        double pbPanBody =
            pbY1 * (0.72 + 0.14 * pmBody) + pbY2 * (0.18 + 0.06 * ajBreathCtl) +
            pbY3 * (0.050 + 0.025 * pmRad) + pbY4 * (0.014 + 0.012 * pmRad) +
            pbSpec * (0.045 + 0.025 * (1 - pmBody)) +
            ajBoreReturn * (0.012 + 0.026 * pmRefl);
        double pbPanRad = (pbY2 - pbY1) * (0.008 + 0.048 * pmRad) *
                          (0.78 + 0.28 * ajBreathCtl);
        double pbPanAir =
            pbNhi * (0.0010 + 0.0048 * pmAper) * (0.30 + 0.70 * ajBreathCtl);
        pbCore = pbPanBody + pbPanRad + pbPanAir;
      }
      if (ppModel == 5) {
        double pbBotBody = pbY1 * (0.88 + 0.10 * pmCavQ) +
                           pbY2 * (0.055 + 0.035 * pmCav) + pbY3 * 0.012 +
                           pbSpec * (0.025 + 0.020 * (1 - pmCavQ)) +
                           ajBoreReturn * (0.018 + 0.040 * pmRefl);
        double pbBotAir =
            pbNlp * (0.0008 + 0.0038 * pmAper) * (0.28 + 0.72 * ajBreathCtl);
        pbCore = pbBotBody + pbBotAir;
      }
      if (ppModel == 6) {
        double pbShLowC =
            1 - exp(-2 * pi *
                    min(680 + shBreathCtl * 420 + abs(shEmbDrift) * 500,
                        sr * 0.22) /
                    sr);
        double pbShLow = pxShAirLP + (ncol - pxShAirLP) * pbShLowC;
        pxShAirLP = pbShLow;
        double pbShHi = ncol - pbShLow;
        double pbShTopC =
            1 -
            exp(-2 * pi *
                min(3200 + pbTimb * 1500 + shBreathCtl * 650, sr * 0.30) / sr);
        pbShBand = pxShAirHP + (pbShHi - pxShAirHP) * pbShTopC;
        pxShAirHP = pbShBand;
        double pbShBreath =
            pbShBand * (0.0022 + 0.0115 * pbAir + 0.0045 * shBreathCtl) *
            (0.42 + 0.76 * pmAper) * (0.52 + 0.48 * shBreathCtl);
        double pbShAttack =
            pbShBand * shBreathAttack * (0.0035 + 0.0090 * pmAper);
        double pbShWoodDrive = 1.02 + 0.72 * pmBody + 0.18 * pmTaper;
        double pbShWood = tanh((pbY1 * 0.56 + pbY2 * 0.23 - pbY3 * 0.09 +
                                shBoreReturn * 0.27 + pbWGRaw * 0.15) *
                               pbShWoodDrive);
        double pbShHollow = (pbY1 - pbY2 * 0.60 + pbY3 * 0.23) *
                            (0.055 + 0.105 * pmBody + 0.045 * pmTaper);
        double pbShBody = pbModes * (0.54 + 0.12 * pmBody) +
                          pbShWood * (0.24 + 0.20 * pmBody) + pbShHollow +
                          pbSpec * (0.028 + 0.018 * (1 - pmBody)) +
                          pbWGRaw * (0.018 + 0.040 * pmRefl) +
                          shBoreReturn * (0.016 + 0.035 * pmRefl);
        double pbShRad = (pbY2 - pbY1) * (0.010 + 0.070 * pmRad) *
                             (0.74 + 0.32 * shBreathCtl) *
                             (1 + 0.14 * shEmbDrift) +
                         pbShHollow * (0.018 + 0.028 * pmBody);
        double pbShMicro = clamp(1 + shBreathLF * (0.012 + 0.020 * pmAper) +
                                     shEmbDrift * (0.035 + 0.030 * pmEdge),
                                 0.91, 1.09);
        pbCore = pbShBody * pbShMicro + pbShRad + pbShBreath + pbShAttack;
      }
      if (ppModel == 7) {
        double pbMouthHz =
            (1450 + pbTimb * 2500 + ajBreathCtl * 420) * (0.72 + 0.56 * pmCav);
        double pbMouthC = 1 - exp(-2 * pi * min(pbMouthHz, sr * 0.32) / sr);
        double pbMouthLP = pxMouthFormLP + (pbY1 - pxMouthFormLP) * pbMouthC;
        pxMouthFormLP = pbMouthLP;
        double pbMouthNoiseTarget =
            (pbNhi * (0.00012 + 0.00340 * pmAper + 0.00070 * pbAir) +
             pbNlp * (0.00005 + 0.00110 * pmAper)) *
                (0.28 + 0.72 * ajBreathCtl) +
            pbNhi * ajBreathAttack * (0.00015 + 0.00180 * pmAper);
        double pbMouthNoiseC = 1 - exp(-1 / (0.018 * sr));
        double pbMouthNoise =
            pxMouthAirLP + (pbMouthNoiseTarget - pxMouthAirLP) * pbMouthNoiseC;
        pxMouthAirLP = pbMouthNoise;
        pbCore = pbY1 * (0.88 + 0.08 * pmBody) +
                 (pbY1 - pbMouthLP) * (0.040 + 0.045 * pmRad) +
                 ajBoreReturn * (0.008 + 0.015 * pmRefl) + pbMouthNoise;
      }
      if (ppModel == 8) {
        double pbOcaHz =
            (500 + pbForm * 720 + pbTimb * 180 + ajBreathCtl * 120) *
            (0.72 + 0.58 * pmCav);
        double pbOcaC = 1 - exp(-2 * pi * min(pbOcaHz, sr * 0.22) / sr);
        double pbOcaLP = pxOcaCavLP + (pbModes - pxOcaCavLP) * pbOcaC;
        pxOcaCavLP = pbOcaLP;
        double pbOcaAirTarget = pbNlp * (0.00028 + 0.00085 * pbAir) *
                                (0.30 + 0.70 * ajBreathAttack);
        double pbOcaAirC = 1 - exp(-1 / (0.024 * sr));
        double pbOcaAir =
            pxOcaAirLP + (pbOcaAirTarget - pxOcaAirLP) * pbOcaAirC;
        pxOcaAirLP = pbOcaAir;
        pbCore = pbOcaLP * (0.76 + 0.20 * pmCavQ) +
                 pbY1 * (0.10 + 0.06 * pmBody) +
                 ajBoreReturn * (0.010 + 0.022 * pmRefl) +
                 pbSpec * (0.020 + 0.025 * (1 - pmCavQ)) +
                 pbOcaAir * (0.30 + 0.55 * pmAper);
      }
      double pbBreathOut =
          pbNhi * pbNoiseLevel * (0.35 + 0.65 * pbBlow) * (0.4 + 0.6 * feout);
      double pbRelAir =
          pbRelBand * pbRelShape * pbReleaseLevel * (0.35 + 0.45 * pbRV);
      if (ppModel == 6) {
        pbRelAir = pbRelBand * pbRelShape * (0.0050 + 0.0280 * pmRel) *
                       (0.35 + 0.65 * pbRV) +
                   pbShBand * pbRelShape * (0.0025 + 0.0140 * pmRel) *
                       (0.25 + 0.75 * pbRV);
      }
      double pbMain = tanh((pbCore * pbBodyGain + pbBreathOut) *
                           (0.82 + 0.08 * pbEmb + 0.12 * pmRad)) *
                      clamp(p.wind_mix, 0, 100) * 0.01 * 0.70 *
                      (0.90 + pbPress * 0.12 + pbVel * 0.04) * pbAmp;
      double pbRelease =
          tanh(pbRelAir * 0.70) * clamp(p.wind_mix, 0, 100) * 0.01 * 0.30;
      if (ppModel == 6) {
        pbRelease = tanh(pbRelAir * (0.90 + 0.80 * pmRel)) *
                    clamp(p.wind_mix, 0, 100) * 0.01 * (0.36 + 0.22 * pmRel);
      }
      windSig = pbMain + pbRelease;
    }
    if (ppModel >= 9) {
      double spMix = clamp(p.spipe_mix, 0, 100) * 0.01;
      double spDet = clamp(p.spipe_detune, 0, 100) * 0.01;
      double spCol = clamp(p.spipe_color, 0, 100) * 0.01;
      double spFenv = clamp(p.spipe_fenv, 0, 100) * 0.01;
      double sp1 = windph;
      double sp2 = brph2;
      double spHz = bf;
      double spDt1 = clamp(spHz / sr, 0.0000001, 0.45);
      double spCents = 1.0 + 16.0 * spDet;
      double spRatio = pow(2, spCents / 1200);
      double spDt2 = clamp((spHz * spRatio) / sr, 0.0000001, 0.45);
      windph = wrap(sp1 + spDt1, 0, 1);
      brph2 = wrap(sp2 + spDt2, 0, 1);
      double spSpine =
          sin(2 * pi * sp1) + sin(4 * pi * sp1) * (0.10 + 0.15 * spCol);
      double spW1 = 0.28 + 0.54 * spCol;
      double spW2 = 0.36 + 0.48 * spCol;
      double spPW1 = 0.38 + 0.18 * spCol;
      double spPW2 = 0.52 - 0.20 * spCol;
      double spOsc1 = vosc(sp1, spDt1, spW1, spPW1);
      double spOsc2 = vosc(sp2, spDt2, spW2, spPW2);
      double spSynth =
          (spOsc1 + spOsc2 * (0.38 + 0.50 * spDet)) / (1.38 + 0.50 * spDet);
      if (ppModel == 10) {
        spW1 = 0.18 + 0.34 * spCol;
        spW2 = 0.62 + 0.28 * spCol;
        spPW1 = 0.46 + 0.12 * spCol;
        spPW2 = 0.30 + 0.20 * spCol;
        spOsc1 = vosc(sp1, spDt1, spW1, spPW1);
        spOsc2 = vosc(sp2, spDt2, spW2, spPW2);
        spSynth = (spOsc1 * 0.72 + spOsc2 * (0.46 + 0.44 * spDet)) /
                  (1.18 + 0.44 * spDet);
      }
      double spPre = mix(spSpine * 0.70, spSynth, spMix);
      double spOpen =
          clamp(0.08 + spCol * 0.34 + feout * spFenv * (0.48 + 0.34 * vm) +
                    ppPressure * 0.18 + (ppTimbre - 0.5) * 0.16,
                0.015, 1);
      double spCut = 220 + pow(spOpen, 1.42) * 12600;
      if (ppModel == 10)
        spCut = 160 + pow(spOpen, 1.62) * 9400;
      double spCoef = 1 - exp(-2 * pi * min(spCut, sr * 0.42) / sr);
      double spFilt = windlp1 + (spPre - windlp1) * spCoef;
      windlp1 = spFilt;
      double spEdgeSig = spPre - spFilt;
      double spAir =
          ncol *
          (0.0015 + ppPressure * 0.012 + clamp(p.wind_air, 0, 100) * 0.00016) *
          ppGate;
      double spDrive = 1.02 + spCol * 0.52;
      if (ppModel == 9)
        spDrive = 1.12 + spCol * 0.64;
      windSig = tanh((spFilt + spEdgeSig * (0.08 + 0.18 * spFenv) + spAir) *
                     spDrive) *
                clamp(p.wind_mix, 0, 100) * 0.01 * 0.82 *
                (1 + ppPressure * 0.14) * ppGate;
    }
  }
  double malSig = 0;
  double malSigR = 0;

  double modalSig = 0;

  double strL = 0;
  double strR = 0;

  double brsig = 0;

  double boreSig = 0;
  if (p.bore_mix > 0.001) {
    double bm = clamp(p.bore_mix, 0, 100) * 0.01;
    double bt = clamp(p.bore_tone, 0, 100) * 0.01;
    double bfom = clamp(p.bore_formant, 0, 100) * 0.01;
    double bq = clamp(p.bore_q, 0, 100) * 0.01;
    double be = clamp(p.bore_edge, 0, 100) * 0.01;
    double bn = clamp(p.bore_noise, 0, 100) * 0.01;
    double bg = clamp(veout * vscale, 0, 1);
    double bsrc =
        (windSig + brsig) * (0.68 + 0.34 * be) + ncol * bn * 0.0016 * bg;
    double f1 = 120 + bt * 1180;
    double f2 = 420 + bfom * 3000;
    double f3 = 1250 + bt * 1050 + bfom * 1850;
    double tau = 0.0035 + 0.050 * bq;
    double rb1 = exp(-1 / (tau * sr));
    double rb2 = exp(-1 / ((tau * 0.76 + 0.002) * sr));
    double rb3 = exp(-1 / ((tau * 0.52 + 0.0015) * sr));
    double by1 = bsrc * (1 - rb1) * 4 +
                 2 * rb1 * cos(2 * pi * min(f1, sr * 0.42) / sr) * bo1a -
                 rb1 * rb1 * bo1b;
    bo1b = bo1a;
    bo1a = by1;
    double by2 = bsrc * (1 - rb2) * 4 +
                 2 * rb2 * cos(2 * pi * min(f2, sr * 0.42) / sr) * bo2a -
                 rb2 * rb2 * bo2b;
    bo2b = bo2a;
    bo2a = by2;
    double by3 = bsrc * (1 - rb3) * 4 +
                 2 * rb3 * cos(2 * pi * min(f3, sr * 0.42) / sr) * bo3a -
                 rb3 * rb3 * bo3b;
    bo3b = bo3a;
    bo3a = by3;
    double bw1 = 1.25 - bt * 0.74 + (1 - bfom) * 0.12;
    double bw2 = 0.42 + bfom * 0.92;
    double bw3 = 0.08 + be * 0.72 + bfom * 0.20;
    boreSig = tanh((by1 * bw1 + by2 * bw2 + by3 * bw3) * (1.45 + 0.30 * bq)) *
              bm * bg;
  }
  double percSig = 0;

  double fxSig = 0;

  double ensL = 0;
  double ensR = 0;

  double voiceL = 0;
  double voiceR = 0;

  double timpSig = 0;

  double impL = 0;
  double impR = 0;

  double pnoL = 0;
  double pnoR = 0;

  double gtrL = 0;
  double gtrR = 0;

  double mixsum = osc1 * l1 + osc2 * l2 + osc3 * l3 + ncol * namp * 0.5 +
                  subosc * subl + ring * ringl * 0.7 + fbk * fbl * 1.25 +
                  fmout * 7 * clamp(p.fm_mix * 0.01, 0, 1) +
                  orgout * 7 * clamp(p.organ_mix * 0.01, 0, 1) +
                  wtout * 7 * clamp(p.wt_mix * 0.01, 0, 1);
  double hpout = 0;
  double coreactive = abs(l1) + abs(l2) + abs(l3) + abs(nzl) + abs(subl) +
                      abs(ringl) + abs(fbl) + abs(p.fm_mix) + abs(p.organ_mix) +
                      abs(p.wt_mix);
  if (coreactive > 0.0001) {
    double rawmix = mixsum * 0.10;
    double predrive = 1 + ds * 0.32;
    double xin = tanh(rawmix * predrive);
    double kt = (cur - 60) * p.kbamt * 0.01;
    double fcut =
        cs * pow(2, kt / 12 + feout * p.envamt + fmv + osc3 * p.osc3_fm +
                        vf_oct + clamp(note.kpressure, 0, 1) * 0.30 +
                        (clamp(note.ktimbre, 0, 1) - 0.5) * 0.16);
    fcut = clamp(fcut, 15, min(20000, sr * 0.43));
    double gg = tan(pi * fcut / sr);
    double ga = gg / (1 + gg);
    double bb = 1 / (1 + gg);
    double k = clamp(rs * 0.38, 0, 3.85);
    double os1 = s1;
    double os2 = s2;
    double os3 = s3;
    double os4 = s4;
    double ss = (ga * ga * ga * os1 + ga * ga * os2 + ga * os3 + os4) * bb;
    double ga4 = ga * ga * ga * ga;
    double yest = (ga4 * xin + ss) / (1 + k * ga4);
    double u = tanh(xin - k * yest);
    double v1 = (u - os1) * ga;
    double y1 = v1 + os1;
    s1 = y1 + v1;
    double v2 = (y1 - os2) * ga;
    double y2 = v2 + os2;
    s2 = y2 + v2;
    double v3 = (y2 - os3) * ga;
    double y3 = v3 + os3;
    s3 = y3 + v3;
    double v4 = (y3 - os4) * ga;
    double y4 = v4 + os4;
    s4 = y4 + v4;
    double fout = mix(y2, y4, clamp(p.slope, 0, 1));
    fbk = fout;
    double hpc = clamp(p.hpf_cut, 10, min(4000, sr * 0.20));
    double hpa = 1 - exp(-2 * pi * hpc / sr);
    double hpl = hpstate + (fout - hpstate) * hpa;
    hpstate = hpl;
    hpout = p.hpf_cut <= 10.1 ? fout : fout - hpl;
  } else {
    fbk = 0;
  }
  double ce = clickenv;
  if (envtrig)
    ce = 1;
  else
    ce = ce * exp(-5 / (max(p.click_decay, 1) * 0.001 * sr));
  if (ce < 0.00001)
    ce = 0;
  clickenv = ce;
  double clicksig = noise() * ce * clamp(p.click_amt, 0, 100) * 0.0018;
  double kickmode = clamp((p.penv_amt - 3) / 28, 0, 1) *
                    clamp((22 - p.vs) / 22, 0, 1) *
                    clamp((900 - p.vd) / 900, 0, 1);
  double kp = kickph;
  if (envtrig && kickmode > 0.01)
    kp = 0;
  double kdrop = pe * pe;
  double drumroot = cur - 12;
  if (p.penv_amt > 18)
    drumroot = 31 + (cur - 36) * 0.06;
  double kdt =
      clamp(mtof(drumroot + max(p.penv_amt, 0) * kdrop) / sr, 0.0000001, 0.45);
  double kickbody = sin(2 * pi * kp);
  kickph = wrap(kp + kdt, 0, 1);
  double kickshape =
      tanh(kickbody * (1.30 + clamp(p.click_amt, 0, 100) * 0.010));
  double kicksig = kickshape * veout * vscale * kickmode * 1.02;
  double tp = clamp(p.transient_punch, 0, 100) * 0.01;
  double transmeter = pe * clamp(abs(p.penv_amt) / 24, 0, 1) +
                      ne * clamp(p.noise_env_amt * 0.01, 0, 1) +
                      ce * clamp(p.click_amt * 0.01, 0, 1);
  double transboost = 1 + tp * clamp(transmeter, 0, 1) * 1.25;
  double mainpre = (hpout * veout * vscale * amod * (1 - kickmode * 0.94) +
                    clicksig + kicksig) *
                   transboost;
  double modelamp = veout * vscale;
  double sw = clamp(p.saw_mix * 0.01, 0, 1);
  double ssw = clamp(p.ss_width, 0, 100) * 0.01;
  double ssb = clamp(p.ss_bite, 0, 100) * 0.01;
  double ssh = clamp(p.ss_hard, 0, 100) * 0.01;
  double ssidegain = 0.12 + ssw * 0.50;
  double ssideL = (sswideL - sstack) * sw * ssidegain * modelamp;
  double ssideR = (sswideR - sstack) * sw * ssidegain * modelamp;
  double ssedgeL = 0;
  double ssedgeR = 0;
  if (p.saw_mix > 0.001) {
    double sslpcoef =
        1 - exp(-2 * pi * (1800 + ssb * 4200 + jpedge * 2600) / sr);
    double ssl = sslpL + (sswideL - sslpL) * sslpcoef;
    sslpL = ssl;
    double ssr = sslpR + (sswideR - sslpR) * sslpcoef;
    sslpR = ssr;
    ssedgeL = (sswideL - ssl) * sw * (ssb * 0.32 + jpedge * 0.25) * modelamp;
    ssedgeR = (sswideR - ssr) * sw * (ssb * 0.32 + jpedge * 0.25) * modelamp;
  }
  double pcmL = 0;
  double pcmR = 0;
  double menvamt = clamp(p.model_amp_env, 0, 100) * 0.01;
  double menvg = mix(1, veout, menvamt);
  double globalRangeLo = clamp(p.str_low_note, 0, 127);
  double globalRangeHi = max(globalRangeLo, clamp(p.str_high_note, 0, 127));
  double globalRangeGate =
      (note.knote >= globalRangeLo) && (note.knote <= globalRangeHi);
  double orgsidepost =
      orgside * 7 * clamp(p.organ_mix * 0.01, 0, 1) * 0.095 * veout * vscale;
  double preL =
      leftDc(mainpre + orgsidepost + strL * modelamp + brsig * modelamp +
             pnoL * modelamp + gtrL * veout * vscale +
             (plL + windSig + malSig + modalSig + boreSig + percSig + fxSig +
              ensL + voiceL + timpSig + impL) *
                 menvg +
             pcmL + ssideL + ssedgeL) *
      globalRangeGate;
  double preR =
      rightDc(mainpre - orgsidepost + strR * modelamp + brsig * modelamp +
              pnoR * modelamp + gtrR * veout * vscale +
              (plR + windSig * 0.985 + malSigR + modalSig * 0.985 +
               boreSig * 0.992 + percSig * 0.98 + fxSig * 0.97 + ensR + voiceR +
               timpSig * 0.985 + impR) *
                  menvg +
              pcmR + ssideR + ssedgeR) *
      globalRangeGate;
  double eqc1 = 1 - exp(-2 * pi * 180 / sr);
  double eqc2 = 1 - exp(-2 * pi * 900 / sr);
  double eqc3 = 1 - exp(-2 * pi * min(4200, sr * 0.20) / sr);
  double e180L = eql180L + (preL - eql180L) * eqc1;
  double e180R = eql180R + (preR - eql180R) * eqc1;
  eql180L = e180L;
  eql180R = e180R;
  double e900L = eql900L + (preL - eql900L) * eqc2;
  double e900R = eql900R + (preR - eql900R) * eqc2;
  eql900L = e900L;
  eql900R = e900R;
  double e4200L = eql4200L + (preL - eql4200L) * eqc3;
  double e4200R = eql4200R + (preR - eql4200R) * eqc3;
  eql4200L = e4200L;
  eql4200R = e4200R;
  double eloL = e180L;
  double eloR = e180R;
  double ebodyL = e900L - e180L;
  double ebodyR = e900R - e180R;
  double epresL = e4200L - e900L;
  double epresR = e4200R - e900R;
  double eairL = preL - e4200L;
  double eairR = preR - e4200R;
  double glo = dbtoa((clamp(p.toneeq_low, 0, 100) - 50) * 0.18);
  double gbody = dbtoa((clamp(p.toneeq_body, 0, 100) - 50) * 0.18);
  double gpres = dbtoa((clamp(p.toneeq_pres, 0, 100) - 50) * 0.18);
  double gair = dbtoa((clamp(p.toneeq_air, 0, 100) - 50) * 0.18);
  preL = eloL * glo + ebodyL * gbody + epresL * gpres + eairL * gair;
  preR = eloR * glo + ebodyR * gbody + epresR * gpres + eairR * gair;
  double cam = clamp(p.comp_amt, 0, 100) * 0.01;
  double dynL = preL;
  double dynR = preR;
  if (cam > 0.001) {
    double pk = max(abs(preL), abs(preR));
    double envc = compenv;
    double atms = 0.5 + clamp(p.comp_attack, 0, 100) * 0.22;
    double rlms = 35 + clamp(p.comp_release, 0, 100) * 4.4;
    double catk = 1 - exp(-1 / (atms * 0.001 * sr));
    double crel = 1 - exp(-1 / (rlms * 0.001 * sr));
    if (pk > envc)
      envc = envc + (pk - envc) * catk;
    else
      envc = envc + (pk - envc) * crel;
    compenv = envc;
    double thr = 0.42 - 0.28 * cam;
    double ratio = 1 + 9 * cam;
    double target = 1;
    if (envc > thr)
      target = pow(thr / max(envc, 0.00001), 1 - 1 / ratio);
    double cg = compgain;
    double gcoef = target < cg ? catk : crel;
    cg = cg + (target - cg) * gcoef;
    compgain = cg;
    double mup = dbtoa(clamp(p.comp_makeup, 0, 100) * 0.12);
    dynL = preL * cg * mup;
    dynR = preR * cg * mup;
  }
  double clp = clamp(p.soft_clip, 0, 100) * 0.01;
  if (clp > 0.001) {
    double cd = 1 + clp * 4.4;
    dynL = mix(dynL, tanh(dynL * cd), clp);
    dynR = mix(dynR, tanh(dynR * cd), clp);
  }
  double sdrive = 1 + sats * 0.48 + sw * ssh * 1.55 + sw * jpbody * 0.35;
  if ((sats > 0.001) || (sw > 0.001)) {
    result.left = tanh(dynL * sdrive) * dbtoa(vols);
    result.right = tanh(dynR * sdrive) * dbtoa(vols);
  } else {
    result.left = dynL * 0.90 * dbtoa(vols);
    result.right = dynR * 0.90 * dbtoa(vols);
  }
  pipeWG.advance();
  return result;
}
