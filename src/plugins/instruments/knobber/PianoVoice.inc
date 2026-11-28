// From SUPER KNOBBER PIANO v1.5 (c698c75d886f6c98).
Stereo Voice::process(double samplerate, const Parameters &p,
                      const Note &note) {
  Stereo result;
  double pac = 0;

  double sbdL = 0;

  double sbdR = 0;

  double pdec = 0;

  double pbl = 0;
  double sr = samplerate;
  double oldg = prevgate;
  double keyg = note.kgate > 0;
  double oldkeyg = prevkeygate;
  double keyfall = (!keyg) && (oldkeyg > 0);
  double keyrise = keyg && (oldkeyg == 0);
  prevkeygate = keyg;
  double pedalctl = max(p.sustain, note.pedal ? 1.0 : 0.0);
  double oldped = prevsustain;
  double pedalfall = (pedalctl <= 0.5) && (oldped > 0.5);
  double pedalrise = (pedalctl > 0.5) && (oldped <= 0.5);
  prevsustain = pedalctl;
  double phold = pnoHoldTime;
  if (keyrise)
    phold = 0;
  if (keyg)
    phold = min(phold + 1 / sr, 12);
  double simrel =
      clamp(0.28 + 0.38 * velm + 0.30 * exp(-phold / 0.22), 0.08, 0.98);
  if (keyfall) {
    double rawrel = clamp(note.krelvel, 0, 1);
    pnoRelLatch = (rawrel > 0.015)
                      ? clamp(rawrel * 0.72 + simrel * 0.28, 0.05, 1)
                      : simrel;
  }
  pnoHoldTime = phold;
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
  if (envtrig) {
    double rawvm = clamp(note.kvel / 127, 0, 1);
    double vcurve = clamp(p.pno_vel_curve, 0, 100);
    double vexp = pow(2, (vcurve - 50) / 50);
    vm = pow(max(rawvm, 0.0001), vexp);
  }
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
    pac = 1 - exp(-5 / (max(p.penv_attack, 0.1) * 0.001 * sr));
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
      sbdL = clamp(mtof(n1 - sbsemi) / sr, 0.0000001, 0.45);
      sbdR = clamp(mtof(n1 + sbsemi) / sr, 0.0000001, 0.45);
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
    double bodydec = max(p.fm_decay * 2.15, 220) * (1 + pedalctl * 2.8);
    double tinedec = max(p.fm_decay * 0.34, 48) * (1 + pedalctl * 2.0);
    fmb = fmb * exp(-1 / (bodydec * 0.001 * sr));
    fmt = fmt * exp(-1 / (tinedec * 0.001 * sr));
    fme = fme *
          exp(-1 / (max(p.fm_decay, 40) * (1 + pedalctl * 2.2) * 0.001 * sr));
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
    double fmvamt = clamp(p.fm_vel, 0, 100) * 0.01;
    double velbright = mix(1, 0.26 + 1.04 * vm, fmvamt);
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
    double ftine = clamp(p.fm_tine, 0, 100) * 0.01;
    double tinebal = 0.08 + 0.72 * ftine;
    double bodymix = (body1 * 0.70 + body2 * 0.24) * (1.08 - 0.38 * ftine);
    double tinemix =
        (tine1 * tinebal + tine2 * (0.07 + 0.08 * ftine) +
         bell1 * (0.025 + 0.055 * ftine) + bell2 * (0.010 + 0.030 * ftine)) *
        (0.55 + 0.70 * ftine);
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

  double wtout = 0;
  if (p.wt_mix > 0.001) {
    double wp = wtph;
    double wdt = clamp(bf / sr, 0.0000001, 0.45);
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
    double pat = plAtkEnv;
    double prel = plRelEnv;
    if (envtrig) {
      ple = 1;
      pat = 1;
    }
    if (keyfall && (pedalctl <= 0.5))
      prel = 1;
    if (pedalfall)
      prel = 1;
    double pdmp = clamp(p.pluck_damp, 0, 100) * 0.01;
    pdec = 0.065 + 4.6 * (1 - pdmp) * (1 - pdmp);
    ple = ple * exp(-1 / (max(0.040, pdec) * sr));
    if ((!keyg) && (pedalctl <= 0.5))
      ple = ple * exp(-1 / (max(0.026, 0.040 + p.vr * 0.00052) * sr));
    plenv = ple;
    double ppos = 0.06 + 0.88 * clamp(p.pluck_pos, 0, 100) * 0.01;
    double pbr = clamp(p.pluck_bright, 0, 100) * 0.01;
    double pbz = clamp(p.pluck_buzz, 0, 100) * 0.01;
    pat = pat * exp(-1 / ((0.0028 + 0.011 * (1 - pbz)) * sr));
    prel = prel * exp(-1 / ((0.018 + 0.050 * (1 - pbz)) * sr));
    plAtkEnv = pat;
    plRelEnv = prel;
    double ppL = plphL;
    double ppR = plphR;
    double pdt = clamp(bf / sr, 0.0000001, 0.45);
    double pdtR = clamp(bf * (1.00018 + 0.00050 * pbz) / sr, 0.0000001, 0.45);
    plphL = wrap(ppL + pdt, 0, 1);
    plphR = wrap(ppR + pdtR, 0, 1);
    double a1 = abs(sin(pi * ppos));
    double a2 = abs(sin(2 * pi * ppos));
    double a3 = abs(sin(3 * pi * ppos));
    double a4 = abs(sin(4 * pi * ppos));
    double a5 = abs(sin(5 * pi * ppos));
    double a6 = abs(sin(6 * pi * ppos));
    double a7 = abs(sin(7 * pi * ppos));
    double a9 = abs(sin(9 * pi * ppos));
    double plrawL =
        sin(2 * pi * ppL) * a1 + sin(4 * pi * ppL) * a2 * (0.28 + 0.34 * pbr) +
        sin(6 * pi * ppL) * a3 * (0.15 + 0.31 * pbr) +
        sin(8 * pi * ppL) * a4 * (0.07 + 0.25 * pbr) +
        sin(10 * pi * ppL) * a5 * (0.03 + 0.19 * pbr) +
        sin(12 * pi * ppL) * a6 * (0.018 + 0.15 * pbr + 0.13 * pbz) +
        sin(14 * pi * ppL) * a7 * (0.012 + 0.12 * pbr + 0.20 * pbz) +
        sin(18 * pi * ppL) * a9 * (0.006 + 0.11 * pbz);
    double plrawR =
        sin(2 * pi * ppR) * a1 + sin(4 * pi * ppR) * a2 * (0.27 + 0.33 * pbr) +
        sin(6 * pi * ppR) * a3 * (0.16 + 0.29 * pbr) +
        sin(8 * pi * ppR) * a4 * (0.065 + 0.24 * pbr) +
        sin(10 * pi * ppR) * a5 * (0.035 + 0.17 * pbr) +
        sin(12 * pi * ppR) * a6 * (0.020 + 0.14 * pbr + 0.12 * pbz) +
        sin(14 * pi * ppR) * a7 * (0.012 + 0.115 * pbr + 0.19 * pbz) +
        sin(18 * pi * ppR) * a9 * (0.006 + 0.10 * pbz);
    double pnorm = 1.0 + a2 * (0.28 + 0.34 * pbr) + a3 * (0.15 + 0.31 * pbr) +
                   a4 * (0.07 + 0.25 * pbr) + a5 * (0.03 + 0.19 * pbr) +
                   a6 * (0.018 + 0.15 * pbr + 0.13 * pbz) +
                   a7 * (0.012 + 0.12 * pbr + 0.20 * pbz) +
                   a9 * (0.006 + 0.11 * pbz);
    plrawL = plrawL / max(0.86, pnorm);
    plrawR = plrawR / max(0.86, pnorm);
    double pfc = 500 + bf * (0.9 + 2.9 * pbr) + 8400 * pbr;
    double pcoef = 1 - exp(-2 * pi * min(pfc, sr * 0.34) / sr);
    pbl = plbodyL + (plrawL - plbodyL) * pcoef;
    double pbrs = plbodyR + (plrawR - plbodyR) * pcoef;
    plbodyL = pbl;
    plbodyR = pbrs;

    double quillness = pbz * clamp((0.60 - ppos) * 4.0, 0, 1);
    double pickupness = pbz * clamp((ppos - 0.32) * 3.5, 0, 1);
    double qbright = sin(2 * pi * wrap(ppL * 11.0, 0, 1)) * 0.31 +
                     sin(2 * pi * wrap(ppL * 17.0, 0, 1)) * 0.22 +
                     sin(2 * pi * wrap(ppL * 23.0, 0, 1)) * 0.10;
    double qsrc = (ncol * 0.48 + qbright) * pat * quillness;

    double hpschoirL = (sin(2 * pi * ppL) * 0.22 + sin(4 * pi * ppL) * 0.15 +
                        sin(8 * pi * ppL) * 0.055) *
                       quillness * ple;
    double hpschoirR = (sin(2 * pi * ppR) * 0.21 + sin(4 * pi * ppR) * 0.145 +
                        sin(8 * pi * ppR) * 0.050) *
                       quillness * ple;
    double relscrape =
        ncol * prel * (0.09 + 0.23 * quillness + 0.19 * pickupness);

    double psatL =
        tanh(plrawL * (1.10 + 5.6 * pickupness) * (0.86 + 0.52 * vm));
    double psatR =
        tanh(plrawR * (1.10 + 5.6 * pickupness) * (0.86 + 0.52 * vm));
    double nlofc = 420 + 1100 * ppos;
    double nhifc = 2100 + 4700 * pbr;
    double nloc = 1 - exp(-2 * pi * min(nlofc, sr * 0.12) / sr);
    double nhic = 1 - exp(-2 * pi * min(nhifc, sr * 0.30) / sr);
    double nloL = plNasLoL + (psatL - plNasLoL) * nloc;
    plNasLoL = nloL;
    double nloR = plNasLoR + (psatR - plNasLoR) * nloc;
    plNasLoR = nloR;
    double nhiL = plNasHiL + (psatL - plNasHiL) * nhic;
    plNasHiL = nhiL;
    double nhiR = plNasHiR + (psatR - plNasHiR) * nhic;
    plNasHiR = nhiR;
    double nasalL = (nhiL - nloL) * pickupness;
    double nasalR = (nhiR - nloR) * pickupness;
    double pattack = ncol * pbr * 0.0019 * ple * (0.42 + 0.70 * vm);
    double pm = clamp(p.pluck_mix, 0, 100) * 0.01;
    double clavbiteL = (nasalL * 0.92 + (psatL - pbl) * 0.34) * pickupness;
    double clavbiteR = (nasalR * 0.92 + (psatR - pbrs) * 0.34) * pickupness;

    double hpmetalL = (sin(2 * pi * wrap(ppL * 6.03, 0, 1)) * 0.16 +
                       sin(2 * pi * wrap(ppL * 9.11, 0, 1)) * 0.10 +
                       sin(2 * pi * wrap(ppL * 13.17, 0, 1)) * 0.055) *
                      quillness * ple;
    double hpmetalR = (sin(2 * pi * wrap(ppR * 6.07, 0, 1)) * 0.15 +
                       sin(2 * pi * wrap(ppR * 9.07, 0, 1)) * 0.095 +
                       sin(2 * pi * wrap(ppR * 13.11, 0, 1)) * 0.052) *
                      quillness * ple;

    double clavqL = (nasalL * 0.62 + (psatL - pbl) * 0.56 + qsrc * 0.10) *
                    pickupness * (0.65 + 0.55 * pat);
    double clavqR = (nasalR * 0.62 + (psatR - pbrs) * 0.56 - qsrc * 0.08) *
                    pickupness * (0.65 + 0.55 * pat);
    plL = ((pbl + clavbiteL + clavqL * 0.58 + hpschoirL * 0.34 +
            hpmetalL * 0.52 + qsrc * 0.34 + pattack) *
               ple +
           relscrape * 0.14) *
          pm * 1.02 * (0.48 + 0.60 * vm);
    plR = ((pbrs + clavbiteR + clavqR * 0.58 + hpschoirR * 0.34 +
            hpmetalR * 0.52 - qsrc * 0.20 - pattack * 0.28) *
               ple +
           relscrape * 0.12) *
          pm * 1.02 * (0.48 + 0.60 * vm);
  }
  double windSig = 0;

  double malSig = 0;
  double malSigR = 0;

  double modalSig = 0;

  double strL = 0;
  double strR = 0;

  double brsig = 0;

  double boreSig = 0;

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
  if (p.piano_mix > 0.001) {
    double phm = pnohammer;
    double e1 = p1e;
    double e2 = p2e;
    double e3 = p3e;
    double e4 = p4e;
    double e5 = p5e;
    if (envtrig) {
      phm = 1;
      e1 = 1;
      e2 = 1;
      e3 = 1;
      e4 = 1;
      e5 = 1;
    }
    double keypos = clamp((cur - 36) / 60, 0, 1);
    pdec = clamp(p.pno_decay, 0, 100) * 0.01;
    double psymbase = clamp(p.pno_symp, 0, 100) * 0.01;
    double pedres = clamp(p.pno_pedal_res, 0, 100) * 0.01;
    double pedalheld = pedalctl > 0.5;
    double psym = clamp(psymbase + pedalheld * pedres * 0.92, 0, 1);
    double pchor = clamp(p.pno_detune, 0, 100) * 0.01;
    double ptine = clamp(p.pno_tine, 0, 100) * 0.01;
    double pstrike = clamp(p.pno_strike, 0, 100) * 0.01;
    double pdamper = clamp(p.pno_damper, 0, 100) * 0.01;
    double prelrsp = clamp(p.pno_release, 0, 100) * 0.01;
    double prelraw = clamp(note.krelvel, 0, 1);
    double prelvel = clamp(pnoRelLatch, 0.05, 1);
    double acoustic = 1 - clamp(ptine * 1.15, 0, 0.90);
    double physMech = clamp((p.pno_phys_mix - 55) * 0.025, 0, 1);
    double fmMech = clamp((24 - p.fm_mix) * 0.0416667, 0, 1);
    double wtMech = clamp((18 - p.wt_mix) * 0.0555556, 0, 1);
    double tineMech = clamp((18 - p.pno_tine) * 0.0555556, 0, 1);
    double pluckMech = clamp((18 - p.pluck_mix) * 0.0555556, 0, 1);
    double mechAcoustic = physMech * fmMech * wtMech * tineMech * pluckMech;
    double prelfactor =
        clamp(1 + prelrsp * (0.55 - prelvel) * 1.75, 0.28, 2.15);
    double pdecsec = (0.85 + 5.55 * pdec) * (1.42 - 0.66 * keypos) *
                     (1 + 0.18 * psym) * (1 + pedalheld * (7.5 + pedres * 8.5));
    e1 = e1 * exp(-1 / (max(0.55, pdecsec) * sr));
    e2 = e2 * exp(-1 / (max(0.34, pdecsec * 0.58) * sr));
    e3 = e3 * exp(-1 / (max(0.20, pdecsec * 0.32) * sr));
    e4 = e4 * exp(-1 / (max(0.12, pdecsec * 0.18) * sr));
    e5 = e5 * exp(-1 / (max(0.075, pdecsec * 0.105) * sr));
    if ((!keyg) && (!pedalheld)) {
      double prelscale =
          clamp(prelfactor * (0.34 + 0.82 * (1 - pdamper)), 0.18, 1.45);
      double preldec = 0.045 + 0.22 * (1 - pdamper);
      e1 = e1 * exp(-1 / (max(0.038, preldec * 1.12 * prelscale) * sr));
      e2 = e2 * exp(-1 / (max(0.032, preldec * 0.70 * prelscale) * sr));
      e3 = e3 * exp(-1 / (max(0.026, preldec * 0.46 * prelscale) * sr));
      e4 = e4 * exp(-1 / (max(0.022, preldec * 0.30 * prelscale) * sr));
      e5 = e5 * exp(-1 / (max(0.018, preldec * 0.20 * prelscale) * sr));
    }
    phm = phm * exp(-1 / ((0.0050 + 0.0038 * (1 - vm)) * sr));
    pnohammer = phm;
    p1e = e1;
    p2e = e2;
    p3e = e3;
    p4e = e4;
    p5e = e5;
    double pph1 = pnoph;
    double pph2 = pnoph2;
    double pph3 = pnoph3;
    double pdt1 = clamp(bf / sr, 0.0000001, 0.45);
    double pchp = pnochph;
    pnochph = wrap(pchp + 0.07 / sr, 0, 1);
    double pchmod = 0;
    double detcents = 0.12 + pchor * 11.8;
    double dmul2 = pow(2, detcents / 1200);
    double dmul3 = pow(2, (-detcents * 0.91) / 1200);
    double pdt2 = clamp((bf * dmul2 * (1.00010 + 0.00034 * keypos)) / sr,
                        0.0000001, 0.45);
    double pdt3 = clamp((bf * dmul3 * (0.99994 - 0.00018 * keypos)) / sr,
                        0.0000001, 0.45);
    pnoph = wrap(pph1 + pdt1, 0, 1);
    pnoph2 = wrap(pph2 + pdt2, 0, 1);
    pnoph3 = wrap(pph3 + pdt3, 0, 1);
    double pbright = clamp(p.pno_bright, 0, 100) * 0.01;
    double hammerbright = clamp(p.hammer, 0, 100) * 0.01;
    double velcolor = 0.66 + 0.52 * vm;
    double pcolor = clamp(
        (0.14 + 0.61 * pbright + 0.25 * hammerbright) * velcolor, 0, 1.30);
    double stretch = 0.00055 + 0.0060 * keypos + 0.0012 * keypos * keypos;
    double strikepos = 0.070 + 0.190 * pstrike;
    double sh2 = 0.52 + 0.48 * abs(sin(2 * pi * strikepos));
    double sh3 = 0.48 + 0.52 * abs(sin(3 * pi * strikepos));
    double sh4 = 0.45 + 0.55 * abs(sin(4 * pi * strikepos));
    double sh5 = 0.43 + 0.57 * abs(sin(5 * pi * strikepos));
    double sh6 = 0.41 + 0.59 * abs(sin(6 * pi * strikepos));
    double sh7 = 0.40 + 0.60 * abs(sin(7 * pi * strikepos));
    double sh8 = 0.39 + 0.61 * abs(sin(8 * pi * strikepos));
    double pm1 = sin(2 * pi * pph1) * e1;
    double pm2 = sin(2 * pi * wrap(pph1 * (2.000 + stretch), 0, 1)) * e2 *
                 (0.22 + 0.34 * pcolor) * sh2;
    double pm3 = sin(2 * pi * wrap(pph1 * (3.003 + stretch * 2.0), 0, 1)) * e3 *
                 (0.085 + 0.29 * pcolor) * sh3;
    double pm4 = sin(2 * pi * wrap(pph1 * (4.011 + stretch * 4.2), 0, 1)) * e4 *
                 (0.026 + 0.21 * pcolor) * sh4;
    double pm5 = sin(2 * pi * wrap(pph1 * (5.031 + stretch * 7.0), 0, 1)) * e5 *
                 (0.009 + 0.145 * pcolor) * sh5;
    double pm6 = sin(2 * pi * wrap(pph1 * (6.064 + stretch * 10.2), 0, 1)) *
                 e5 * (0.004 + 0.092 * pcolor) * sh6;
    double pm7 = sin(2 * pi * wrap(pph1 * (7.112 + stretch * 14.0), 0, 1)) *
                 e5 * (0.002 + 0.055 * pcolor) * sh7;
    double pm8 = sin(2 * pi * wrap(pph1 * (8.174 + stretch * 18.0), 0, 1)) *
                 e5 * (0.001 + 0.032 * pcolor) * sh8;
    double sb2 = sin(2 * pi * pph2) * e1 +
                 sin(2 * pi * wrap(pph2 * (2.001 + stretch * 0.92), 0, 1)) *
                     e2 * (0.20 + 0.26 * pcolor) +
                 sin(2 * pi * wrap(pph2 * (3.008 + stretch * 2.15), 0, 1)) *
                     e3 * (0.070 + 0.20 * pcolor);
    double sb3 = sin(2 * pi * pph3) * e1 +
                 sin(2 * pi * wrap(pph3 * (1.999 + stretch * 1.08), 0, 1)) *
                     e2 * (0.18 + 0.24 * pcolor) +
                 sin(2 * pi * wrap(pph3 * (3.005 + stretch * 1.85), 0, 1)) *
                     e3 * (0.064 + 0.18 * pcolor);
    double epwur = clamp((1.48 - clamp(p.fm_ratio, 0.5, 16)) * 2.15, 0, 1);
    double eprho = 1 - epwur;
    double rhotone =
        (sin(2 * pi * wrap(pph1 * 2.006, 0, 1)) * e3 * (0.42 + 0.16 * vm) +
         sin(2 * pi * wrap(pph1 * 4.018, 0, 1)) * e4 * (0.20 + 0.19 * vm) +
         sin(2 * pi * wrap(pph1 * 7.08, 0, 1)) * e5 * (0.055 + 0.12 * vm));
    double rhfund = sin(2 * pi * pph1) * e1 * 0.30 +
                    sin(2 * pi * wrap(pph1 * 1.006, 0, 1)) * e2 * 0.10;
    double rhpickup = tanh((rhfund + rhotone) * (1.05 + 0.85 * vm));
    double wurbase =
        sin(2 * pi * pph1) * e1 * 0.70 +
        sin(2 * pi * wrap(pph1 * 3.01, 0, 1)) * e2 * (0.12 + 0.18 * vm) +
        sin(2 * pi * wrap(pph1 * 5.04, 0, 1)) * e3 * (0.035 + 0.12 * vm) +
        sin(2 * pi * wrap(pph1 * 7.09, 0, 1)) * e4 * (0.012 + 0.060 * vm);
    double wurbark = tanh(wurbase * (1.20 + 2.55 * vm + 0.90 * pbright));
    double wurreed = wurbase * 0.74 + wurbark * (0.18 + 0.17 * vm);
    double tinewave = (rhpickup * eprho + wurreed * epwur) * ptine;
    double center = pm1 + pm2 + pm3 + pm4 + pm5 + pm6 + pm7 + pm8;
    double sideamt = (0.12 + 0.34 * acoustic) * (0.30 + 0.70 * pchor);
    double norm = 1.56 + 0.74 * pcolor + 0.38 * sideamt + 0.22 * ptine;
    double praw = (center + sb2 * sideamt + sb3 * sideamt * 0.82 + tinewave) /
                  max(1.0, norm);
    double pright = (center * 0.97 + sb3 * sideamt + sb2 * sideamt * 0.76 +
                     tinewave * 0.91) /
                    max(1.0, norm);
    double phn = clamp(p.pno_hnoise, 0, 100) * 0.01;
    double hatkfc = 650 + 2900 * pbright + 2200 * vm;
    double hatkc = 1 - exp(-2 * pi * min(hatkfc, sr * 0.22) / sr);
    double hatklp = pnoatkLP + (ncol - pnoatkLP) * hatkc;
    pnoatkLP = hatklp;
    double hatkhi = ncol - hatklp;
    double felt = sin(2 * pi * wrap(pph1 * (4.6 + 3.2 * pbright), 0, 1));
    double feltbody = sin(
        2 * pi * wrap(pph1 * (1.05 + 0.20 * pstrike + 0.07 * keypos), 0, 1));
    double hammerfelt = ncol * (0.18 + 0.30 * (1 - pbright)) +
                        feltbody * (0.08 + 0.10 * (1 - pbright));
    double phit =
        (hatkhi * (0.24 + 0.52 * phn) + felt * (0.16 + 0.20 * (1 - phn)) +
         hammerfelt * (0.34 + 0.24 * (1 - phn))) *
        phm * clamp(p.hammer, 0, 100) * 0.0120 * (0.34 + 0.94 * vm) *
        (0.80 + 0.20 * pbright);
    double pbodyamt = clamp(p.pno_body, 0, 100) * 0.01;
    double psbd = clamp(p.pno_soundboard, 0, 100) * 0.01;
    double lowfc = 150 + bf * (0.11 + 0.23 * pbodyamt);
    double midfc = 820 + bf * (0.55 + 0.82 * pbodyamt) + pbright * 1300;
    double lowc = 1 - exp(-2 * pi * min(lowfc, sr * 0.14) / sr);
    double midc = 1 - exp(-2 * pi * min(midfc, sr * 0.28) / sr);
    double plowL = pnolowL + (praw - pnolowL) * lowc;
    pnolowL = plowL;
    double plowR = pnolowR + (pright - pnolowR) * lowc;
    pnolowR = plowR;
    double pmidL = pnomidL + (praw - pnomidL) * midc;
    pnomidL = pmidL;
    double pmidR = pnomidR + (pright - pnomidR) * midc;
    pnomidR = pmidR;
    double woodL = pmidL - plowL;
    double woodR = pmidR - plowR;
    double pbodyfc = 900 + bf * (0.72 + 1.10 * pbodyamt) + pbright * 2200;
    double pbc = 1 - exp(-2 * pi * min(pbodyfc, sr * 0.30) / sr);
    pbl = pnobodyL + (praw - pnobodyL) * pbc;
    pnobodyL = pbl;
    double pbrg = pnobodyR + (pright - pnobodyR) * pbc;
    pnobodyR = pbrg;
    double symc = 1 - exp(-1 / ((0.040 + 0.42 * psym) * sr));
    double syL = pnosymL + (praw - pnosymL) * symc;
    pnosymL = syL;
    double syR = pnosymR + (pright - pnosymR) * symc;
    pnosymR = syR;
    double sym2c = 1 - exp(-1 / ((0.18 + 2.35 * psym) * sr));
    double sy2L = pnosym2L + ((syL * 0.72 + syR * 0.28) - pnosym2L) * sym2c;
    pnosym2L = sy2L;
    double sy2R = pnosym2R + ((syR * 0.72 + syL * 0.28) - pnosym2R) * sym2c;
    pnosym2R = sy2R;
    sbdL = (plowL * (0.26 + 0.42 * pbodyamt) + woodL * (0.28 + 0.48 * psbd) +
            pbl * (0.12 + 0.34 * psbd)) *
           acoustic;
    sbdR = (plowR * (0.26 + 0.42 * pbodyamt) + woodR * (0.28 + 0.48 * psbd) +
            pbrg * (0.12 + 0.34 * psbd)) *
           acoustic;
    double bloomL = (syL * 0.080 + sy2L * 0.240 + sy2R * 0.100) * psym *
                    (0.68 + 0.48 * acoustic);
    double bloomR = (syR * 0.080 + sy2R * 0.240 + sy2L * 0.100) * psym *
                    (0.68 + 0.48 * acoustic);

    double pnowarm = clamp((1 - pbright) * (0.54 + 0.46 * pbodyamt), 0, 1);
    double boardL = sbdL * (1.06 + 0.34 * pnowarm) +
                    sbdR * (0.035 + 0.085 * pnowarm) * psbd;
    double boardR = sbdR * (1.06 + 0.34 * pnowarm) +
                    sbdL * (0.035 + 0.085 * pnowarm) * psbd;
    double bloomgain = 1.10 + 0.34 * pnowarm + pedalheld * pedres * 0.35;
    double directgain = 0.56 + 0.20 * pbright;
    double pmix = clamp(p.piano_mix, 0, 100) * 0.01;
    pnoL = (praw * directgain + boardL + bloomL * bloomgain +
            phit * (0.09 + 0.06 * pbright)) *
           pmix * 1.13 * (0.64 + 0.42 * vm);
    pnoR = (pright * directgain + boardR + bloomR * bloomgain +
            phit * (0.08 + 0.05 * pbright)) *
           pmix * 1.13 * (0.64 + 0.42 * vm);
    pac = acoustic;
    if (pac > 0.08) {
      double pex = pnoexc;
      if (envtrig) {
        pex = 1;
        pnr1a = 0;
        pnr1b = 0;
        pnr2a = 0;
        pnr2b = 0;
        pnr3a = 0;
        pnr3b = 0;
        pnr4a = 0;
        pnr4b = 0;
        pnr5a = 0;
        pnr5b = 0;
        pnr6a = 0;
        pnr6b = 0;
        pnr7a = 0;
        pnr7b = 0;
        pnr8a = 0;
        pnr8b = 0;
        pnsl1a = 0;
        pnsl1b = 0;
        pnsr1a = 0;
        pnsr1b = 0;
      }
      double phard = clamp((0.32 + 0.50 * vm + 0.18 * pbright) *
                               (0.58 + 0.42 * hammerbright),
                           0, 1);
      double pextime = 0.0011 + 0.0052 * (1 - phard);
      pex = pex * exp(-1 / (pextime * sr));
      pnoexc = pex;
      double pnoise = ncol * (0.28 + 0.32 * pbright);
      double pfelt = (sin(2 * pi * wrap(pph1 * 1.49, 0, 1)) * 0.48 +
                      sin(2 * pi * wrap(pph1 * 2.37, 0, 1)) * 0.31 +
                      sin(2 * pi * wrap(pph1 * 3.71, 0, 1)) * 0.16);
      pstrike = (pnoise * (0.34 + 0.18 * pbright) +
                 pfelt * (0.50 + 0.22 * (1 - phn))) *
                pex * (0.46 + 1.02 * vm);
      double pib = 0.000035 + keypos * keypos * (0.00042 + 0.00023 * pbright);
      double pgate = 0.30 + 0.70 * g;
      double pdec0 = (2.10 + 7.8 * pdec) * (1.30 - 0.50 * keypos) * pgate;
      if (pdec0 < 0.22)
        pdec0 = 0.22;
      double pf1 = min(bf * sqrt(1 + pib), sr * 0.43);
      double pf2 = min(bf * 2 * sqrt(1 + pib * 4), sr * 0.43);
      double pf3 = min(bf * 3 * sqrt(1 + pib * 9), sr * 0.43);
      double pf4 = min(bf * 4 * sqrt(1 + pib * 16), sr * 0.43);
      double pf5 = min(bf * 5 * sqrt(1 + pib * 25), sr * 0.43);
      double pf6 = min(bf * 6 * sqrt(1 + pib * 36), sr * 0.43);
      double pf7 = min(bf * 7 * sqrt(1 + pib * 49), sr * 0.43);
      double pf8 = min(bf * 8 * sqrt(1 + pib * 64), sr * 0.43);
      double pt1 = max(0.22, pdec0 * 1.00);
      double pt2 = max(0.18, pdec0 * 0.78);
      double pt3 = max(0.14, pdec0 * 0.62);
      double pt4 = max(0.11, pdec0 * 0.50);
      double pt5 = max(0.085, pdec0 * 0.40 * (0.86 + 0.34 * pbright));
      double pt6 = max(0.068, pdec0 * 0.33 * (0.84 + 0.46 * pbright));
      double pt7 = max(0.055, pdec0 * 0.27 * (0.82 + 0.58 * pbright));
      double pt8 = max(0.045, pdec0 * 0.22 * (0.80 + 0.70 * pbright));
      double pr1 = exp(-1 / (pt1 * sr));
      double pr2 = exp(-1 / (pt2 * sr));
      double pr3 = exp(-1 / (pt3 * sr));
      double pr4 = exp(-1 / (pt4 * sr));
      double pr5 = exp(-1 / (pt5 * sr));
      double pr6 = exp(-1 / (pt6 * sr));
      double pr7 = exp(-1 / (pt7 * sr));
      double pr8 = exp(-1 / (pt8 * sr));
      double pvhi = clamp(0.34 + 0.72 * vm + 0.48 * pbright, 0, 1.35);
      double pa1 = 0.86;
      double pa2 = 0.30 + 0.25 * pvhi;
      double pa3 = 0.155 + 0.25 * pvhi;
      double pa4 = 0.078 + 0.19 * pvhi;
      double pa5 = 0.038 + 0.145 * pvhi;
      double pa6 = 0.022 + 0.108 * pvhi;
      double pa7 = 0.012 + 0.078 * pvhi;
      double pa8 = 0.007 + 0.058 * pvhi;
      double py1 = pstrike * (1 - pr1) * 11.0 * pa1 +
                   2 * pr1 * cos(2 * pi * pf1 / sr) * pnr1a - pr1 * pr1 * pnr1b;
      pnr1b = pnr1a;
      pnr1a = py1;
      double py2 = pstrike * (1 - pr2) * 12.0 * pa2 +
                   2 * pr2 * cos(2 * pi * pf2 / sr) * pnr2a - pr2 * pr2 * pnr2b;
      pnr2b = pnr2a;
      pnr2a = py2;
      double py3 = pstrike * (1 - pr3) * 13.0 * pa3 +
                   2 * pr3 * cos(2 * pi * pf3 / sr) * pnr3a - pr3 * pr3 * pnr3b;
      pnr3b = pnr3a;
      pnr3a = py3;
      double py4 = pstrike * (1 - pr4) * 14.0 * pa4 +
                   2 * pr4 * cos(2 * pi * pf4 / sr) * pnr4a - pr4 * pr4 * pnr4b;
      pnr4b = pnr4a;
      pnr4a = py4;
      double py5 = pstrike * (1 - pr5) * 15.0 * pa5 +
                   2 * pr5 * cos(2 * pi * pf5 / sr) * pnr5a - pr5 * pr5 * pnr5b;
      pnr5b = pnr5a;
      pnr5a = py5;
      double py6 = pstrike * (1 - pr6) * 16.0 * pa6 +
                   2 * pr6 * cos(2 * pi * pf6 / sr) * pnr6a - pr6 * pr6 * pnr6b;
      pnr6b = pnr6a;
      pnr6a = py6;
      double py7 = pstrike * (1 - pr7) * 17.0 * pa7 +
                   2 * pr7 * cos(2 * pi * pf7 / sr) * pnr7a - pr7 * pr7 * pnr7b;
      pnr7b = pnr7a;
      pnr7a = py7;
      double py8 = pstrike * (1 - pr8) * 18.0 * pa8 +
                   2 * pr8 * cos(2 * pi * pf8 / sr) * pnr8a - pr8 * pr8 * pnr8b;
      pnr8b = pnr8a;
      pnr8a = py8;
      double pdetc = 0.18 + pchor * 12.6;
      double pfsL = min(pf1 * pow(2, pdetc / 1200), sr * 0.43);
      double pfsR =
          min(pf1 * pow(2, (-pdetc * 0.86 - pchmod * pchor * 0.58) / 1200),
              sr * 0.43);
      double prs = exp(-1 / (max(0.14, pt1 * 0.92) * sr));
      double pysL = pstrike * (1 - prs) * 8.0 * 0.22 +
                    2 * prs * cos(2 * pi * pfsL / sr) * pnsl1a -
                    prs * prs * pnsl1b;
      pnsl1b = pnsl1a;
      pnsl1a = pysL;
      double pysR = pstrike * (1 - prs) * 8.0 * 0.22 +
                    2 * prs * cos(2 * pi * pfsR / sr) * pnsr1a -
                    prs * prs * pnsr1b;
      pnsr1b = pnsr1a;
      pnsr1a = pysR;
      double prcore = py1 + py2 + py3 + py4 + py5 + py6 + py7 + py8;
      double prL = prcore + pysL * (0.22 + 0.20 * psbd + 0.46 * pchor) +
                   (py3 - py5) * 0.052;
      double prR = prcore + pysR * (0.22 + 0.20 * psbd + 0.46 * pchor) +
                   (py4 - py6) * 0.052;
      double rbfc = 540 + 1900 * pbodyamt + 900 * psbd + 0.10 * bf;
      double rbc = 1 - exp(-2 * pi * min(rbfc, sr * 0.24) / sr);
      double rbL = pnrbodyL + (prL - pnrbodyL) * rbc;
      pnrbodyL = rbL;
      double rbR = pnrbodyR + (prR - pnrbodyR) * rbc;
      pnrbodyR = rbR;
      double rboardL =
          rbL * (0.26 + 0.48 * psbd) + (prL - rbL) * (0.22 + 0.35 * pbright);
      double rboardR =
          rbR * (0.26 + 0.48 * psbd) + (prR - rbR) * (0.22 + 0.35 * pbright);
      double presRawL = (prL * 0.62 + rboardL * 0.96);
      double presRawR = (prR * 0.62 + rboardR * 0.96);

      double presL = (presRawL / (1 + 0.075 * abs(presRawL))) * 0.82 * pmix *
                     (0.56 + 0.48 * vm);
      double presR = (presRawR / (1 + 0.075 * abs(presRawR))) * 0.82 * pmix *
                     (0.56 + 0.48 * vm);
      double pblend = clamp(pac * (0.54 + 0.20 * psbd), 0, 0.76);
      pnoL = pnoL * (1 - 0.42 * pblend) + presL * pblend;
      pnoR = pnoR * (1 - 0.42 * pblend) + presR * pblend;
    }
    double pphys = clamp(p.pno_phys_mix, 0, 100) * 0.01 * acoustic;
    if (pphys > 0.001) {
      double pwstiff = clamp(p.pno_stiffness, 0, 100) * 0.01;
      double pwdamp = pdamper;
      double pwduplex = clamp(p.pno_duplex, 0, 100) * 0.01;
      double pwSide = clamp((keypos - 0.04) * 1.22, 0, 1);
      double pwDetC = 0.22 + pchor * 7.8 + pwstiff * (0.20 + 1.55 * keypos);
      double pwf1 = max(22, bf);
      double pwf2 = max(22, bf * pow(2, pwDetC / 1200));
      double pwf3 = max(22, bf * pow(2, (-pwDetC * 0.84) / 1200));
      pwf2 = pwf2 * (1 + pwstiff * keypos * 0.00062);
      pwf3 = pwf3 * (1 + pwstiff * keypos * 0.00039);
      double pwper1 = clamp(sr / pwf1, 2, 8190);
      double pwper2 = clamp(sr / pwf2, 2, 8190);
      double pwper3 = clamp(sr / pwf3, 2, 8190);
      double pwraw1 = pnoWg1.read(pwper1);
      double pwraw2 = pnoWg2.read(pwper2);
      double pwraw3 = pnoWg3.read(pwper3);
      double pwCoef =
          clamp(0.085 + pbright * 0.30 + hammerbright * 0.18 - pwdamp * 0.020,
                0.055, 0.54);
      double pwd1 = pnoWgD1 + (pwraw1 - pnoWgD1) * pwCoef;
      pnoWgD1 = pwd1;
      double pwd2 = pnoWgD2 + (pwraw2 - pnoWgD2) * pwCoef;
      pnoWgD2 = pwd2;
      double pwd3 = pnoWgD3 + (pwraw3 - pnoWgD3) * pwCoef;
      pnoWgD3 = pwd3;
      double pwDecaySec =
          (1.05 + 6.7 * pdec) * (1.22 - 0.48 * keypos) * (1 - 0.05 * pwdamp) +
          psym * 1.10 + pedalheld * (7.5 + pedres * 10.0);
      double pwReleaseSec =
          (0.055 + (1 - pwdamp) * 0.92 + psym * 0.20) * prelfactor;
      double pwfb1 = exp(-pwper1 / (max(0.14, pwDecaySec) * sr));
      double pwfb2 = exp(-pwper2 / (max(0.13, pwDecaySec * 0.90) * sr));
      double pwfb3 = exp(-pwper3 / (max(0.12, pwDecaySec * 0.84) * sr));
      if ((!keyg) && (!pedalheld)) {
        pwfb1 = exp(-pwper1 / (max(0.035, pwReleaseSec) * sr));
        pwfb2 = exp(-pwper2 / (max(0.032, pwReleaseSec * 0.82) * sr));
        pwfb3 = exp(-pwper3 / (max(0.030, pwReleaseSec * 0.72) * sr));
      }
      double pwNoise = ncol * (0.18 + 0.50 * hammerbright) * (0.58 + 0.64 * vm);
      double pwFelt =
          sin(2 * pi *
              wrap(pph1 * (1.30 + 2.8 * pbright + 0.75 * pstrike), 0, 1)) *
          (0.18 + 0.32 * (1 - hammerbright));
      double pwExc = (pwNoise + pwFelt) * envtrig * (0.36 + 0.76 * vm) *
                     (0.52 + 0.48 * hammerbright);
      pnoWg1.write(pwd1 * pwfb1 + pwExc);
      pnoWg2.write(pwd2 * pwfb2 + pwExc * (0.64 + 0.18 * pwSide));
      pnoWg3.write(pwd3 * pwfb3 - pwExc * (0.52 + 0.16 * pwSide));
      double pwStrL = pwraw1 * 0.72 + pwraw2 * (0.26 + 0.20 * pwSide) +
                      pwraw3 * (0.10 + 0.14 * pwSide);
      double pwStrR = pwraw1 * 0.70 + pwraw3 * (0.27 + 0.20 * pwSide) +
                      pwraw2 * (0.09 + 0.13 * pwSide);
      double pwBodyFc = 420 + 1450 * pbodyamt + 850 * psbd + bf * 0.08;
      double pwBodyC = 1 - exp(-2 * pi * min(pwBodyFc, sr * 0.24) / sr);
      double pwbL = pnoWgBodyL + (pwStrL - pnoWgBodyL) * pwBodyC;
      pnoWgBodyL = pwbL;
      double pwbR = pnoWgBodyR + (pwStrR - pnoWgBodyR) * pwBodyC;
      pnoWgBodyR = pwbR;
      double pwDupEnv = clamp(e3 * 0.55 + e4 * 0.32 + e5 * 0.18, 0, 1.10);
      double pwDupL =
          (sin(2 * pi * wrap(pph1 * (6.07 + pwstiff * 0.16), 0, 1)) * 0.55 +
           sin(2 * pi * wrap(pph2 * (8.16 + pwstiff * 0.22), 0, 1)) * 0.30 +
           sin(2 * pi * wrap(pph3 * (10.31 + pwstiff * 0.30), 0, 1)) * 0.15) *
          pwDupEnv * pwduplex;
      double pwDupR =
          (sin(2 * pi * wrap(pph1 * (6.11 + pwstiff * 0.14), 0, 1)) * 0.52 +
           sin(2 * pi * wrap(pph3 * (8.22 + pwstiff * 0.20), 0, 1)) * 0.31 +
           sin(2 * pi * wrap(pph2 * (10.24 + pwstiff * 0.28), 0, 1)) * 0.17) *
          pwDupEnv * pwduplex;
      double pwwarm = clamp((1 - pbright) * (0.50 + 0.50 * pbodyamt), 0, 1);
      double pwRawL = (pwStrL * (0.66 + 0.06 * pbright) +
                       pwbL * (0.70 + 0.72 * psbd + 0.20 * pwwarm) +
                       pwDupL * (0.10 + 0.10 * pbright));
      double pwRawR = (pwStrR * (0.66 + 0.06 * pbright) +
                       pwbR * (0.70 + 0.72 * psbd + 0.20 * pwwarm) +
                       pwDupR * (0.10 + 0.10 * pbright));
      double pwPhysL = (pwRawL / (1 + 0.085 * abs(pwRawL))) * 0.76 * pmix *
                       (0.58 + 0.46 * vm);
      double pwPhysR = (pwRawR / (1 + 0.085 * abs(pwRawR))) * 0.76 * pmix *
                       (0.58 + 0.46 * vm);

      double pwBlend = clamp(pphys * (0.48 + 0.22 * psbd), 0, 0.70);
      pnoL = pnoL * (0.92 - 0.16 * pwBlend) + pwPhysL * pwBlend;
      pnoR = pnoR * (0.92 - 0.16 * pwBlend) + pwPhysR * pwBlend;
    }
    double pairctl = clamp((p.toneeq_air - 50) * 0.020, 0, 1);
    double ppresctl = clamp((p.toneeq_pres - 50) * 0.018, 0, 1);
    double pshine = clamp((pbright - 0.28) * 1.72 + ppresctl * 0.52 +
                              pairctl * 0.56 + vm * 0.08,
                          0, 1.55) *
                    acoustic;
    double ch2L =
        (bf * 2.004 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (2.004 + stretch * 0.82), 0, 1))
            : 0;
    double ch3L =
        (bf * 3.011 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (3.011 + stretch * 1.90), 0, 1))
            : 0;
    double ch4L =
        (bf * 4.026 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (4.026 + stretch * 4.20), 0, 1))
            : 0;
    double ch5L =
        (bf * 5.050 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (5.050 + stretch * 7.10), 0, 1))
            : 0;
    double ch6L =
        (bf * 6.082 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (6.082 + stretch * 10.4), 0, 1))
            : 0;
    double ch8L =
        (bf * 8.170 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (8.170 + stretch * 18.0), 0, 1))
            : 0;
    double ch10L =
        (bf * 10.26 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (10.26 + stretch * 24.0), 0, 1))
            : 0;
    double ch12L =
        (bf * 12.39 < sr * 0.44)
            ? sin(2 * pi * wrap(pph1 * (12.39 + stretch * 31.0), 0, 1))
            : 0;
    double ch2R =
        (bf * 2.002 < sr * 0.44)
            ? sin(2 * pi * wrap(pph2 * (2.002 + stretch * 0.76), 0, 1))
            : 0;
    double ch3R =
        (bf * 3.017 < sr * 0.44)
            ? sin(2 * pi * wrap(pph2 * (3.017 + stretch * 2.04), 0, 1))
            : 0;
    double ch4R =
        (bf * 4.019 < sr * 0.44)
            ? sin(2 * pi * wrap(pph3 * (4.019 + stretch * 3.80), 0, 1))
            : 0;
    double ch5R =
        (bf * 5.061 < sr * 0.44)
            ? sin(2 * pi * wrap(pph2 * (5.061 + stretch * 7.55), 0, 1))
            : 0;
    double ch6R =
        (bf * 6.071 < sr * 0.44)
            ? sin(2 * pi * wrap(pph3 * (6.071 + stretch * 9.85), 0, 1))
            : 0;
    double ch8R =
        (bf * 8.190 < sr * 0.44)
            ? sin(2 * pi * wrap(pph3 * (8.190 + stretch * 17.2), 0, 1))
            : 0;
    double ch10R =
        (bf * 10.31 < sr * 0.44)
            ? sin(2 * pi * wrap(pph2 * (10.31 + stretch * 23.0), 0, 1))
            : 0;
    double ch12R =
        (bf * 12.34 < sr * 0.44)
            ? sin(2 * pi * wrap(pph3 * (12.34 + stretch * 32.0), 0, 1))
            : 0;
    double chenv2 = clamp(e2 * 0.88 + e3 * 0.28, 0, 1.20);
    double chenv3 = clamp(e3 * 0.82 + e4 * 0.34, 0, 1.16);
    double chenv4 = clamp(e4 * 0.76 + e5 * 0.42, 0, 1.12);
    double chenv5 = clamp(e4 * 0.30 + e5 * 0.82, 0, 1.08);
    double chenv6 = clamp(e5 * 0.98 + e4 * 0.08, 0, 1.02);
    double chenv8 = clamp(e5 * 0.78, 0, 0.90);
    double chenv10 = clamp(e5 * 0.56, 0, 0.72);
    double chenv12 = clamp(e5 * 0.42, 0, 0.58);
    double chrL =
        (ch2L * 0.37 * chenv2 + ch3L * 0.34 * chenv3 + ch4L * 0.26 * chenv4 +
         ch5L * 0.18 * chenv5 + ch6L * 0.125 * chenv6 + ch8L * 0.072 * chenv8 +
         ch10L * 0.036 * chenv10 + ch12L * 0.020 * chenv12) *
        pshine;
    double chrR =
        (ch2R * 0.35 * chenv2 + ch3R * 0.35 * chenv3 + ch4R * 0.25 * chenv4 +
         ch5R * 0.185 * chenv5 + ch6R * 0.128 * chenv6 + ch8R * 0.075 * chenv8 +
         ch10R * 0.038 * chenv10 + ch12R * 0.021 * chenv12) *
        pshine;
    double chrlofc = 980 + 260 * keypos;
    double chrhifc = 7600 + 3400 * pbright + 1100 * vm;
    double chrloc = 1 - exp(-2 * pi * min(chrlofc, sr * 0.17) / sr);
    double chrhic = 1 - exp(-2 * pi * min(chrhifc, sr * 0.36) / sr);
    double chrloL = pnowLo_L + (chrL - pnowLo_L) * chrloc;
    pnowLo_L = chrloL;
    double chrloR = pnowLo_R + (chrR - pnowLo_R) * chrloc;
    pnowLo_R = chrloR;
    double chrhiL = pnowHi_L + (chrL - pnowHi_L) * chrhic;
    pnowHi_L = chrhiL;
    double chrhiR = pnowHi_R + (chrR - pnowHi_R) * chrhic;
    pnowHi_R = chrhiR;
    double chrbandL = chrhiL - chrloL;
    double chrbandR = chrhiR - chrloR;
    double pshL = tanh(pnoL * (1.55 + 1.30 * pshine));
    double pshR = tanh(pnoR * (1.55 + 1.30 * pshine));
    double pshsrcL = pshL - pnoL * 0.70;
    double pshsrcR = pshR - pnoR * 0.70;
    double pexlofc = 1350;
    double pexhifc = 9100;
    double pexloc = 1 - exp(-2 * pi * pexlofc / sr);
    double pexhic = 1 - exp(-2 * pi * min(pexhifc, sr * 0.37) / sr);
    double pexloL = pnowExLo_L + (pshsrcL - pnowExLo_L) * pexloc;
    pnowExLo_L = pexloL;
    double pexloR = pnowExLo_R + (pshsrcR - pnowExLo_R) * pexloc;
    pnowExLo_R = pexloR;
    double pexhiL = pnowExHi_L + (pshsrcL - pnowExHi_L) * pexhic;
    pnowExHi_L = pexhiL;
    double pexhiR = pnowExHi_R + (pshsrcR - pnowExHi_R) * pexhic;
    pnowExHi_R = pexhiR;
    double pexbandL = pexhiL - pexloL;
    double pexbandR = pexhiR - pexloR;
    double pwide = 0.06 + 0.18 * pchor;
    double psparkL =
        chrbandL * (0.30 + 0.38 * pshine) + pexbandL * (0.045 + 0.090 * pshine);
    double psparkR =
        chrbandR * (0.30 + 0.38 * pshine) + pexbandR * (0.045 + 0.090 * pshine);
    pnoL = pnoL + psparkL + psparkR * pwide;
    pnoR = pnoR + psparkR + psparkL * pwide;

    double honky = clamp((pchor - 0.16) * 2.9, 0, 1) * acoustic;
    double hkbeatL = (sin(2 * pi * wrap(pph1 * 1.0063, 0, 1)) -
                      sin(2 * pi * wrap(pph1 * 0.9948, 0, 1))) *
                     e1 * 0.22;
    double hkbeatR = (sin(2 * pi * wrap(pph2 * 1.0051, 0, 1)) -
                      sin(2 * pi * wrap(pph2 * 0.9939, 0, 1))) *
                     e1 * 0.22;
    double hkspringL = (sin(2 * pi * wrap(pph1 * 2.73, 0, 1)) * e2 * 0.18 +
                        sin(2 * pi * wrap(pph1 * 4.91, 0, 1)) * e3 * 0.11 +
                        sin(2 * pi * wrap(pph1 * 7.37, 0, 1)) * e4 * 0.055);
    double hkspringR = (sin(2 * pi * wrap(pph2 * 2.69, 0, 1)) * e2 * 0.18 +
                        sin(2 * pi * wrap(pph2 * 4.87, 0, 1)) * e3 * 0.11 +
                        sin(2 * pi * wrap(pph2 * 7.31, 0, 1)) * e4 * 0.055);
    pnoL = pnoL + (hkbeatL + hkspringL) * honky * (0.50 + 0.28 * vm);
    pnoR = pnoR + (hkbeatR + hkspringR) * honky * (0.50 + 0.28 * vm);
    double pglue = clamp(pshine * 0.050, 0, 0.075);
    double pglL = tanh(pnoL * (1.10 + 0.34 * pshine)) * 0.96;
    double pglR = tanh(pnoR * (1.10 + 0.34 * pshine)) * 0.96;
    pnoL = mix(pnoL, pglL, pglue);
    pnoR = mix(pnoR, pglR, pglue);

    double koff = pnoKeyOffEnv;
    if (keyfall && (pedalctl <= 0.5))
      koff = 1;
    if (pedalfall)
      koff = max(koff, 0.72);
    double koffdec = 0.040 + 0.105 * (1 - prelvel) * (0.42 + 0.58 * prelrsp);
    koff = koff * exp(-1 / (max(0.024, koffdec) * sr));
    pnoKeyOffEnv = koff;
    double koffamt = clamp(p.pno_keyoff, 0, 100) * 0.01;
    double koffraw = ncol * (0.24 + 0.24 * prelvel);
    double kofffc = 170 + 520 * (0.28 + 0.72 * prelvel);
    double koffc = 1 - exp(-2 * pi * min(kofffc, sr * 0.075) / sr);
    double kofflp = pnoKeyOffLP + (koffraw - pnoKeyOffLP) * koffc;
    pnoKeyOffLP = kofflp;
    double thud = pnoThudEnv;
    if (keyfall && (pedalctl <= 0.5)) {
      double thudtrig = 0.66 + 0.34 * prelvel;
      thud = max(thud, thudtrig);
    }
    if (pedalfall)
      thud = max(thud, 0.52 + 0.34 * pedres);
    double thuddec = 0.064 + 0.085 * (1 - prelvel) + 0.050 * prelrsp;
    thud = thud * exp(-1 / (max(0.034, thuddec) * sr));
    pnoThudEnv = thud;
    double thudhz = 58 + 42 * keypos + 16 * prelvel;
    double thudhz2 = 104 + 58 * keypos + 20 * prelvel;
    double thudph = wrap(pnoThudPh + thudhz / sr, 0, 1);
    pnoThudPh = thudph;
    double thudph2 = wrap(pnoThudPh2 + thudhz2 / sr, 0, 1);
    pnoThudPh2 = thudph2;
    double thudtone =
        sin(2 * pi * thudph) * 0.68 + sin(2 * pi * thudph2) * 0.27;
    double koffsig = (thudtone * 0.86 + kofflp * 0.14) * thud * koffamt *
                     (0.052 + 0.145 * acoustic) * mechAcoustic;
    pnoL = pnoL + koffsig;
    pnoR = pnoR + koffsig * 0.90;

    double dmp = pnoDamperEnv;
    if (keyfall && (pedalctl <= 0.5))
      dmp = max(dmp, 0.56 + 0.44 * prelvel);
    if (pedalfall)
      dmp = max(dmp, 0.52 + 0.42 * pedres);
    double dmpdec = 0.050 + 0.090 * (1 - pdamper) + 0.045 * (1 - prelvel);
    dmp = dmp * exp(-1 / (max(0.030, dmpdec) * sr));
    pnoDamperEnv = dmp;
    double dmpfc = 135 + 470 * (0.22 + 0.78 * pdamper);
    double dmpc = 1 - exp(-2 * pi * min(dmpfc, sr * 0.065) / sr);
    double dmplp = pnoDamperLP + (ncol - pnoDamperLP) * dmpc;
    pnoDamperLP = dmplp;
    double dmpsig = dmplp * dmp * koffamt * (0.045 + 0.120 * acoustic) *
                    (0.68 + 0.32 * prelrsp) * mechAcoustic;
    pnoL = pnoL + dmpsig;
    pnoR = pnoR + dmpsig * 0.87;

    double pwidth = clamp(p.pno_width, 0, 100) * 0.01;
    double pmid = (pnoL + pnoR) * 0.5;
    double pside = (pnoL - pnoR) * 0.5 * (0.35 + 1.30 * pwidth);
    pnoL = pmid + pside;
    pnoR = pmid - pside;
  }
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
                      ce * clamp(p.click_amt * 0.01, 0, 1) +
                      pnohammer * clamp(p.piano_mix * 0.01, 0, 1) * 0.85;
  double transboost = 1 + tp * clamp(transmeter, 0, 1) * 1.25;
  double mainpre = (hpout * veout * vscale * amod * (1 - kickmode * 0.94) +
                    clicksig + kicksig) *
                   transboost;
  double modelamp = veout * vscale;
  double pnog = pnoGateEnv;
  if (keyrise)
    pnog = 1;
  if (keyg || (pedalctl > 0.5))
    pnog = 1;
  else {
    double pgrsec = 0.040 + 0.34 * (1 - clamp(p.pno_damper, 0, 100) * 0.01) +
                    0.12 * clamp(p.pno_release, 0, 100) * 0.01;
    pnog = pnog * exp(-1 / (max(0.030, pgrsec) * sr));
  }
  pnoGateEnv = pnog;
  double pnotinegate = clamp(p.pno_tine, 0, 100) * 0.01;
  double pnoModelAmp = pnog * vscale;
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
  double orgsidepost =
      orgside * 7 * clamp(p.organ_mix * 0.01, 0, 1) * 0.095 * veout * vscale;
  double preL =
      leftDc(mainpre + orgsidepost + strL * modelamp + brsig * modelamp +
             pnoL * pnoModelAmp * amod + gtrL * veout * vscale +
             (plL * amod + windSig + malSig + modalSig + boreSig + percSig +
              fxSig + ensL + voiceL + timpSig + impL) *
                 menvg +
             pcmL + ssideL + ssedgeL);
  double preR =
      rightDc(mainpre - orgsidepost + strR * modelamp + brsig * modelamp +
              pnoR * pnoModelAmp * amod + gtrR * veout * vscale +
              (plR * amod + windSig * 0.985 + malSigR + modalSig * 0.985 +
               boreSig * 0.992 + percSig * 0.98 + fxSig * 0.97 + ensR + voiceR +
               timpSig * 0.985 + impR) *
                  menvg +
              pcmR + ssideR + ssedgeR);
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
  pnoWg1.advance();
  pnoWg2.advance();
  pnoWg3.advance();
  return result;
}
