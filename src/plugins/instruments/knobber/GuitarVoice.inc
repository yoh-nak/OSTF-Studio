// Native port of SUPER KNOBBER GUITAR v1.0 (a6b1648106049dac).
Stereo Voice::process(double samplerate, const Parameters &p,
                      const Note &note) {
  Stereo result;
  double pk = 0;
  double phard = 0;
  double airLpR = 0;
  double airLpL = 0;
  double airC = 0;
  double airFc = 0;
  double pnoise = 0;
  double tph = 0;
  double s3R = 0;
  double s3L = 0;
  double s2R = 0;
  double s2L = 0;
  double ep2 = 0;
  double ep1 = 0;
  double sdamp = 0;
  double y4 = 0;
  double y3 = 0;
  double y2 = 0;
  double y1 = 0;
  double woodR = 0;
  double woodL = 0;
  double me = 0;
  double pm = 0;
  double pbl = 0;
  double ppos = 0;
  double pdec = 0;
  double wdt = 0;
  double wp = 0;
  double bodymix = 0;
  double fmp = 0;
  double sbdR = 0;
  double sbdL = 0;
  double pac = 0;
  double sr = samplerate;
  double oldg = prevgate;
  double keyg = note.kgate > 0;
  double susNow = max(p.sustain, note.pedal) > 0.5;
  double pedalRelease = (prevsus > 0.5) && (!susNow) && (!keyg);
  prevsus = susNow;
  double srt = susRelTail;
  if (pedalRelease)
    srt = 1;
  srt = srt * exp(-1 / (0.90 * sr));
  susRelTail = srt;
  double g = keyg || (susNow && (oldg > 0));
  double newnote = note.ktrig != prevtrig;
  prevtrig = note.ktrig;
  double rising = g && (oldg == 0);
  double falling = (!g) && (oldg > 0);
  prevgate = g;
  double monoLegato = p.mono_mode > 0.5;
  double artStyle = clamp(p.gtr_artic_style, 0, 15);
  double artHammer = clamp(1 - abs(artStyle - 1), 0, 1);
  double artPull = clamp(1 - abs(artStyle - 2), 0, 1);
  double artSlide = clamp(1 - abs(artStyle - 3), 0, 1);
  double artTap = clamp(1 - abs(artStyle - 4), 0, 1);
  double artBrush = clamp(1 - abs(artStyle - 5), 0, 1);
  double artRake = clamp(1 - abs(artStyle - 6), 0, 1);
  double artScrape = clamp(1 - abs(artStyle - 7), 0, 1);
  double artBend = clamp(1 - abs(artStyle - 8), 0, 1);
  double artPreBend = clamp(1 - abs(artStyle - 9), 0, 1);
  double artRelease = clamp(1 - abs(artStyle - 10), 0, 1);
  double artTremPick = clamp(1 - abs(artStyle - 11), 0, 1);
  double artTrill = clamp(1 - abs(artStyle - 12), 0, 1);
  double artWhammy = clamp(1 - abs(artStyle - 13), 0, 1);
  double artSwell = clamp(1 - abs(artStyle - 14), 0, 1);
  double artTapHarm = clamp(1 - abs(artStyle - 15), 0, 1);
  double artSigned = note.knote - gtrArtPrevNote;
  double artDelta = abs(artSigned);
  double artUp = clamp(artSigned * 4, 0, 1);
  double artDown = clamp(-artSigned * 4, 0, 1);
  double artMove = newnote && g && (gtrArtHadNote > 0.5) && (artDelta > 0.25);
  if (newnote) {
    gtrArtPrevNote = note.knote;
    gtrArtHadNote = 1;
  }
  double envtrig =
      rising || ((p.env_retrig > 0.5) && newnote && g && !monoLegato);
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
  double gtimeBase = p.glide * 0.001;
  double gtimeSlide = clamp(p.gtr_slide_ms, 10, 800) * 0.001 *
                      (0.78 + 0.048 * min(artDelta, 8));
  double gtime = mix(gtimeBase, gtimeSlide, artSlide);
  double portaActive = (p.porta_on > 0.5) || (artSlide > 0.5);
  if (portaActive && (gtime > 0.0005))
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

  double gvRate = clamp(p.gtr_vib_rate, 2, 9);
  double gvDepth = clamp(p.gtr_vib_depth, 0, 1);
  double gvBias = clamp(p.gtr_vib_bias, 0, 100) * 0.01;
  double gvHuman = clamp(p.gtr_vib_human, 0, 100) * 0.01;
  double gvFadeMs = clamp(p.gtr_vib_fade, 0, 2000);

  if (envtrig) {
    gvph = 0;
    gvfade = 0;
    gvcycle = 0;
  }
  double gvr = gvrand;
  double gvp = gvph;
  double gvRateMod = gvRate * (1 + gvr * 0.055 * gvHuman);
  double gvnext = gvp + gvRateMod / sr;
  if (gvnext >= 1) {
    gvnext = gvnext - 1;
    gvr = noise();
    gvcycle = gvcycle + 1;
  }
  gvph = gvnext;
  gvrand = gvr;

  double gvf = gvfade;
  if (gvFadeMs <= 0.1)
    gvf = 1;
  else
    gvf = gvf + (1 - gvf) * (1 - exp(-5 / (max(gvFadeMs, 1) * 0.001 * sr)));
  gvfade = gvf;

  double gvsin = sin(2 * pi * gvp);
  double gvup = 0.5 - 0.5 * cos(2 * pi * gvp);
  double gvshape = mix(gvsin, gvup, gvBias);
  gvshape = gvshape * (1 + gvr * 0.12 * gvHuman);
  double gtrVib =
      gvshape * gvDepth * gvf * clamp(g, 0, 1) * clamp(p.gtr_vib_on, 0, 1);

  double bendAmt = clamp(p.gtr_bend_amt, 0, 3);
  double bendMs = clamp(p.gtr_bend_ms, 20, 600);

  double be = gtrBendEnv;
  if (envtrig && artBend > 0.5)
    be = 0;
  if (artBend > 0.5 && g > 0)
    be = be + (1 - be) * (1 - exp(-5 / (bendMs * 0.001 * sr)));
  else
    be = be * exp(-1 / (0.045 * sr));
  gtrBendEnv = be;
  double artBendPitch = be * bendAmt * artBend;

  double artPreBendPitch = bendAmt * artPreBend;

  double relE = gtrReleaseEnv;
  if (envtrig && artRelease > 0.5)
    relE = 1;
  if (artRelease > 0.5 && g > 0)
    relE = relE * exp(-4.6 / (bendMs * 0.001 * sr));
  else
    relE = relE * exp(-1 / (0.035 * sr));
  gtrReleaseEnv = relE;
  double artReleasePitch = relE * bendAmt * artRelease;

  double trph = gtrTrillPhase;
  if (envtrig && artTrill > 0.5)
    trph = 0;
  trph = wrap(trph + clamp(p.gtr_trill_rate, 2, 18) / sr, 0, 1);
  gtrTrillPhase = trph;
  double trGate = clamp(sin(2 * pi * trph) * 12 + 0.5, 0, 1);
  double artTrillPitch = trGate * clamp(p.gtr_trill_interval, 1, 12) * artTrill;

  double wph = gtrWhammyPhase;
  if (envtrig && artWhammy > 0.5)
    wph = 0;
  wph = wrap(wph + clamp(p.gtr_whammy_rate, 0.2, 6) / sr, 0, 1);
  gtrWhammyPhase = wph;
  double artWhammyPitch =
      sin(2 * pi * wph) * clamp(p.gtr_whammy_depth, -12, 12) * artWhammy;

  double artTapHarmPitch = 12 * artTapHarm;

  double pmod = lfo * p.lfo_pitch * lf + mwvib + gtrVib + artBendPitch +
                artPreBendPitch + artReleasePitch + artTrillPitch +
                artWhammyPitch + artTapHarmPitch;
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
                clamp(p.gtr_tuning_offset, -12, 0) +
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
    double bodydec = max(p.fm_decay * 2.15, 220);
    double tinedec = max(p.fm_decay * 0.34, 48);
    fmb = fmb * exp(-1 / (bodydec * 0.001 * sr));
    fmt = fmt * exp(-1 / (tinedec * 0.001 * sr));
    fme = fme * exp(-1 / (max(p.fm_decay, 40) * 0.001 * sr));
    fmbodyenv = fmb;
    fmtineenv = fmt;
    fmenv2 = fme;
    fmp = fmph;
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
    bodymix = (body1 * 0.70 + body2 * 0.24);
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
    pdec = 0.08 + 4.9 * (1 - pdmp) * (1 - pdmp);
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
    ppos = 0.06 + 0.88 * clamp(p.pluck_pos, 0, 100) * 0.01;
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
    pbl = plbodyL + (plrawL - plbodyL) * pcoef;
    double pbrs = plbodyR + (plrawR - plbodyR) * pcoef;
    plbodyL = pbl;
    plbodyR = pbrs;
    double pattack = ncol * clamp(p.pluck_bright, 0, 100) * 0.00035 * ple *
                     (0.45 + 0.72 * vm);
    pm = clamp(p.pluck_mix, 0, 100) * 0.01;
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
      double rwPressure = ppPressure;
      double rwTimbre = ppTimbre;
      double rwTimbShift = (rwTimbre - 0.5) * 0.24;
      double rwReedX = clamp(rwReed + rwPressure * 0.18, 0, 1);
      double rwFormX = clamp(rwForm + rwTimbShift, 0, 1);
      wp = windph;
      double wf = bf * pow(2, (lfo * rwVib * (0.16 + 0.10 * rwPressure)) / 12);
      wdt = clamp(wf / sr, 0.0000001, 0.45);
      windph = wrap(wp + wdt, 0, 1);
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
      double rwSrc = sin(2 * pi * wp) * rwH1 +
                     sin(4 * pi * wp) * rwH2 * rwReedX +
                     sin(6 * pi * wp) * rwH3 * rwReedX +
                     sin(8 * pi * wp) * rwH4 * rwReedX +
                     sin(10 * pi * wp) * rwH5 * rwReedX +
                     sin(12 * pi * wp) * rwH6 * rwReedX +
                     sin(14 * pi * wp) * rwH7 * rwReedX +
                     sin(16 * pi * wp) * rwH8 * rwReedX;
      double rwSat = 0.90 + rwReedX * 0.72 + rwNasal * 0.28;
      double rwRaw = tanh(rwSrc * rwSat);
      double rwFc1 =
          180 + rwFormX * 3650 + rwBT * 950 + feout * (180 + 720 * rwReedX);
      double rwFc2 =
          620 + rwFormX * 4200 + rwBF * 1900 + feout * (260 + 900 * rwReedX);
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
      double rwNoise =
          ncol *
          (0.003 + rwBreath * 0.040 + rwAir * 0.025 + rwPressure * 0.020) *
          (0.30 + 0.70 * feout) * ppGate;
      double rwTone = rwLp1 * rwFundW + rwBand * rwBandW + rwHigh * rwHighW +
                      rwRaw * (0.06 + 0.13 * rwReedX) + rwNoise;
      double rwExprGain = 1 + rwPressure * 0.16;
      windSig = tanh(rwTone * (0.90 + 0.24 * rwReedX)) *
                clamp(p.wind_mix, 0, 100) * 0.01 * 0.72 * rwExprGain * ppGate;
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
  if (p.mallet_mix > 0.001) {
    me = malenv;
    double mh = malhit;
    if (envtrig) {
      me = 1;
      mh = 1;
    }
    double mdec = 0.050 + 6.3 * pow(clamp(p.mallet_decay, 0, 100) * 0.01, 1.72);
    me = me * exp(-1 / (max(0.038, mdec) * sr));
    if (g == 0)
      me = me * exp(-1 / (0.22 * sr));
    malenv = me;
    mh = mh * exp(-1 / (0.0032 * sr));
    malhit = mh;
    double hard = clamp(p.mallet_hard, 0, 100) * 0.01;
    double inh = clamp(p.mallet_inharm, 0, 100) * 0.01;
    double mres = clamp(p.mallet_res, 0, 100) * 0.01;
    double mp = malph;
    double mpr = malphR;
    double mdt = clamp(bf / sr, 0.0000001, 0.45);
    double mdtr =
        clamp((bf * (1 + 0.00008 + inh * 0.00062)) / sr, 0.0000001, 0.45);
    malph = wrap(mp + mdt, 0, 1);
    malphR = wrap(mpr + mdtr, 0, 1);
    double metalBlend = clamp((inh - 0.30) / 0.42, 0, 1);
    metalBlend = metalBlend * metalBlend * (3 - 2 * metalBlend);
    double woodAmt = 1 - metalBlend;
    double ew0 = pow(max(me, 0), 0.78);
    double ew1 = pow(max(me, 0), 3.0);
    double ew2 = pow(max(me, 0), 5.2);
    double ew3 = pow(max(me, 0), 7.2);
    woodL = sin(2 * pi * mp) * 1.42 * ew0 +
            sin(2 * pi * wrap(mp * 3.932, 0, 1)) * 0.115 * ew1 +
            sin(2 * pi * wrap(mp * 9.538, 0, 1)) * 0.020 * ew2 +
            sin(2 * pi * wrap(mp * 16.69, 0, 1)) * 0.0035 * ew3;
    woodR = sin(2 * pi * mpr) * 1.40 * ew0 +
            sin(2 * pi * wrap(mpr * 3.918, 0, 1)) * 0.110 * ew1 +
            sin(2 * pi * wrap(mpr * 9.57, 0, 1)) * 0.019 * ew2 +
            sin(2 * pi * wrap(mpr * 16.61, 0, 1)) * 0.0032 * ew3;
    double wloHz = min(max(240, bf * 0.70), 1800);
    double whiHz = min(max(850, bf * 3.7), 6200);
    double wclo = 1 - exp(-2 * pi * wloHz / sr);
    double wchi = 1 - exp(-2 * pi * whiHz / sr);
    double wlo = woodlpLo + (ncol - woodlpLo) * wclo;
    woodlpLo = wlo;
    double whi = woodlpHi + (ncol - woodlpHi) * wchi;
    woodlpHi = whi;
    double woodBand = (whi - wlo) * 0.52;
    double woodKnock =
        (woodBand * 0.50 + sin(2 * pi * wrap(mp * 2.88, 0, 1)) * 0.14 +
         sin(2 * pi * wrap(mp * 5.72, 0, 1)) * 0.025) *
        mh * (0.10 + 0.42 * hard);
    double woodHollow = (sin(2 * pi * mp) * 0.46 +
                         sin(2 * pi * wrap(mp * 0.503, 0, 1)) * 0.095) *
                        pow(max(me, 0), 1.22) * (0.48 + 0.52 * (1 - hard));
    double em0 = pow(max(me, 0), 0.66);
    double em1 = pow(max(me, 0), 0.86);
    double em2 = pow(max(me, 0), 1.04);
    double em3 = pow(max(me, 0), 1.28);
    double em4 = pow(max(me, 0), 1.56);
    double em5 = pow(max(me, 0), 1.90);
    double metalL = sin(2 * pi * mp) * 0.44 * em0 +
                    sin(2 * pi * wrap(mp * 2.756, 0, 1)) * 0.82 * em1 +
                    sin(2 * pi * wrap(mp * 5.404, 0, 1)) * 0.62 * em2 +
                    sin(2 * pi * wrap(mp * 8.933, 0, 1)) * 0.40 * em3 +
                    sin(2 * pi * wrap(mp * 13.344, 0, 1)) * 0.235 * em4 +
                    sin(2 * pi * wrap(mp * 18.645, 0, 1)) * 0.110 * em5;
    double metalR = sin(2 * pi * mpr) * 0.44 * em0 +
                    sin(2 * pi * wrap(mpr * 2.748, 0, 1)) * 0.80 * em1 +
                    sin(2 * pi * wrap(mpr * 5.423, 0, 1)) * 0.60 * em2 +
                    sin(2 * pi * wrap(mpr * 8.901, 0, 1)) * 0.39 * em3 +
                    sin(2 * pi * wrap(mpr * 13.401, 0, 1)) * 0.230 * em4 +
                    sin(2 * pi * wrap(mpr * 18.58, 0, 1)) * 0.108 * em5;
    double metalHit =
        (sin(2 * pi * wrap(mp * (10.8 + inh * 5.7), 0, 1)) * 0.30 +
         sin(2 * pi * wrap(mp * (18.2 + inh * 6.5), 0, 1)) * 0.14 +
         ncol * 0.006) *
        mh * (0.10 + 0.42 * hard);
    double metalHitR =
        (sin(2 * pi * wrap(mpr * (10.7 + inh * 5.8), 0, 1)) * 0.29 +
         sin(2 * pi * wrap(mpr * (18.4 + inh * 6.3), 0, 1)) * 0.135 +
         ncol * 0.005) *
        mh * (0.10 + 0.42 * hard);
    double sweet = metalBlend * mres * (1 - hard * 0.72);
    double haloL =
        (sin(2 * pi * wrap(mp * 2.001, 0, 1)) * 0.22 * pow(max(me, 0), 0.70) +
         sin(2 * pi * wrap(mp * 3.002, 0, 1)) * 0.14 * pow(max(me, 0), 0.86) +
         sin(2 * pi * wrap(mp * 4.004, 0, 1)) * 0.095 * pow(max(me, 0), 1.02) +
         sin(2 * pi * wrap(mp * 6.006, 0, 1)) * 0.050 * pow(max(me, 0), 1.28)) *
        sweet;
    double haloR =
        (sin(2 * pi * wrap(mpr * 1.998, 0, 1)) * 0.22 * pow(max(me, 0), 0.70) +
         sin(2 * pi * wrap(mpr * 2.997, 0, 1)) * 0.14 * pow(max(me, 0), 0.86) +
         sin(2 * pi * wrap(mpr * 4.011, 0, 1)) * 0.092 * pow(max(me, 0), 1.02) +
         sin(2 * pi * wrap(mpr * 6.021, 0, 1)) * 0.048 *
             pow(max(me, 0), 1.28)) *
        sweet;
    double rawWoodL = (woodL * (0.74 + 0.34 * mres) + woodHollow + woodKnock);
    double rawWoodR =
        (woodR * (0.74 + 0.34 * mres) + woodHollow * 0.97 + woodKnock * 0.92);
    double rawMetalL = (metalL * (0.60 + 0.42 * mres) + metalHit + haloL);
    double rawMetalR = (metalR * (0.60 + 0.42 * mres) + metalHitR + haloR);
    double rawML = mix(rawWoodL, rawMetalL, metalBlend);
    double rawMR = mix(rawWoodR, rawMetalR, metalBlend);
    double mlev =
        clamp(p.mallet_mix, 0, 100) * 0.01 * 0.82 * (0.48 + 0.58 * vm);
    malSig = rawML * mlev;
    malSigR = rawMR * mlev;
  }
  double modalSig = 0;
  if (p.modal_mix > 0.001) {
    double mex = modalexc;
    if (envtrig)
      mex = 1;
    double mexlen = 0.006 + 0.052 * (1 - clamp(p.modal_excite, 0, 100) * 0.01);
    mex = mex * exp(-1 / (mexlen * sr));
    modalexc = mex;
    double mm = clamp(p.modal_mat, 0, 100) * 0.01;
    double md = clamp(p.modal_decay, 0, 100) * 0.01;
    double mb = clamp(p.modal_bright, 0, 100) * 0.01;
    double ms = clamp(p.modal_size, 0, 100) * 0.01;
    double ex = ncol * mex *
                (0.16 + 0.48 * clamp(p.modal_excite, 0, 100) * 0.01) *
                (0.46 + 0.58 * vm);
    double mr1 = 1.0;
    double mr2 = 2.0 + 0.10 * mm;
    double mr3 = 3.0 + 0.36 * mm;
    double mr4 = 4.0 + 0.92 * mm;
    double szmul = 0.91 + 0.18 * ms;
    double mf1 = min(bf * mr1 * szmul, sr * 0.40);
    double mf2 = min(bf * mr2 * szmul, sr * 0.40);
    double mf3 = min(bf * mr3 * szmul, sr * 0.40);
    double mf4 = min(bf * mr4 * szmul, sr * 0.40);
    double mt1 = 0.12 + 4.8 * md;
    double mt2 = 0.08 + 2.7 * md;
    double mt3 = 0.055 + 1.55 * md;
    double mt4 = 0.035 + 0.90 * md;
    double r1 = exp(-1 / (mt1 * sr));
    double r2 = exp(-1 / (mt2 * sr));
    double r3 = exp(-1 / (mt3 * sr));
    double r4 = exp(-1 / (mt4 * sr));
    y1 = ex * (1 - r1) * 5 + 2 * r1 * cos(2 * pi * mf1 / sr) * md1a -
         r1 * r1 * md1b;
    md1b = md1a;
    md1a = y1;
    y2 = ex * (1 - r2) * 5 + 2 * r2 * cos(2 * pi * mf2 / sr) * md2a -
         r2 * r2 * md2b;
    md2b = md2a;
    md2a = y2;
    y3 = ex * (1 - r3) * 5 + 2 * r3 * cos(2 * pi * mf3 / sr) * md3a -
         r3 * r3 * md3b;
    md3b = md3a;
    md3a = y3;
    y4 = ex * (1 - r4) * 5 + 2 * r4 * cos(2 * pi * mf4 / sr) * md4a -
         r4 * r4 * md4b;
    md4b = md4a;
    md4a = y4;
    double modalRaw = (y1 + y2 * (0.22 + 0.34 * mb) + y3 * (0.08 + 0.30 * mb) +
                       y4 * (0.025 + 0.22 * mb));
    double modalLev = clamp(p.modal_mix, 0, 100) * 0.01;
    modalSig = modalRaw * 0.72 * modalLev;
  }
  double strL = 0;
  double strR = 0;
  if (p.str_mix > 0.001) {
    double inst = clamp(p.str_instrument, 0, 4);
    double wi0 = clamp(1 - abs(inst - 0), 0, 1);
    double wv0 = clamp(1 - abs(inst - 1), 0, 1);
    double wc0 = clamp(1 - abs(inst - 2), 0, 1);
    double wb0 = clamp(1 - abs(inst - 3), 0, 1);
    double ws = clamp(1 - abs(inst - 4), 0, 1);
    double wi = wi0 + ws * 0.34;
    double wv = wv0 + ws * 0.29;
    double wc = wc0 + ws * 0.25;
    double wb = wb0 + ws * 0.12;
    double art = clamp(p.str_articulation, 0, 4);
    double aSus = clamp(1 - abs(art - 0), 0, 1);
    double aTre = clamp(1 - abs(art - 1), 0, 1);
    double aPiz = clamp(1 - abs(art - 2), 0, 1);
    double aSpi = clamp(1 - abs(art - 3), 0, 1);
    double aMar = clamp(1 - abs(art - 4), 0, 1);
    double pressure = clamp(p.str_bow_pressure, 0, 100) * 0.01;
    double bowpos = clamp(p.str_bow_position, 0, 100) * 0.01;
    double vibdep = clamp(p.str_vib_depth, 0, 100) * 0.01;
    double vibrate = clamp(p.str_vib_rate, 0, 100) * 0.01;
    double patk = clamp(p.str_pizz_attack, 0, 100) * 0.01;
    pdec = clamp(p.str_pizz_decay, 0, 100) * 0.01;
    sdamp = clamp(p.str_damping, 0, 100) * 0.01;
    double rough = clamp(p.str_bow_rough, 0, 100) * 0.01;
    double instBright = 1.00 * wi + 0.84 * wv + 0.66 * wc + 0.47 * wb;
    double instSize = 0.16 * wi + 0.37 * wv + 0.69 * wc + 0.98 * wb;
    double bodyFcBase = 9000 * wi + 6900 * wv + 4550 * wc + 2700 * wb;
    double bodyRes1 = 510 * wi + 405 * wv + 270 * wc + 145 * wb;
    double bodyRes2 = 1020 * wi + 790 * wv + 520 * wc + 286 * wb;
    double rangeLo = clamp(p.str_low_note, 0, 127);
    double rangeHi = max(rangeLo, clamp(p.str_high_note, 0, 127));
    double rangeGate = (note.knote >= rangeLo) && (note.knote <= rangeHi);
    double svph = strVibPh;
    double vibHz = 3.7 + vibrate * 4.1;
    strVibPh = wrap(svph + vibHz / sr, 0, 1);
    double vibSemi =
        sin(2 * pi * svph) * vibdep * (0.075 + 0.33 * (1 - 0.20 * instSize));
    ep1 = ensphase1;
    ep2 = ensphase2;
    ensphase1 = wrap(ep1 + 0.19 / sr, 0, 1);
    ensphase2 = wrap(ep2 + 0.31 / sr, 0, 1);
    double ensembleMix = clamp(p.ensemble, 0, 100) * 0.01;
    double ensamt = ensembleMix * (0.00145 + ws * 0.00072);
    double modL = (sin(2 * pi * ep1) + 0.44 * sin(2 * pi * ep2)) * ensamt;
    double modR =
        (sin(2 * pi * ep2 + 1.9) + 0.44 * sin(2 * pi * ep1 + 2.5)) * ensamt;
    double spL = strphL;
    double spR = strphR;
    s2L = str2phL;
    s2R = str2phR;
    s3L = str3phL;
    s3R = str3phR;
    double sdtL =
        clamp((bf * pow(2, (vibSemi + modL) / 12)) / sr, 0.0000001, 0.45);
    double sdtR =
        clamp((bf * pow(2, (vibSemi + modR) / 12)) / sr, 0.0000001, 0.45);
    double s2dtL =
        clamp((bf * pow(2, (vibSemi + 0.076 + modL * 0.62) / 12)) / sr,
              0.0000001, 0.45);
    double s2dtR =
        clamp((bf * pow(2, (vibSemi - 0.083 + modR * 0.62) / 12)) / sr,
              0.0000001, 0.45);
    double s3dtL =
        clamp((bf * pow(2, (vibSemi - 0.132 + modL * 0.38) / 12)) / sr,
              0.0000001, 0.45);
    double s3dtR =
        clamp((bf * pow(2, (vibSemi + 0.126 + modR * 0.38) / 12)) / sr,
              0.0000001, 0.45);
    double hb =
        clamp((0.70 + 0.62 * instBright + 0.48 * bowpos) * (1 - 0.28 * sdamp),
              0.42, 1.62);
    double hhi = hb * hb;
    double shL =
        (sin(2 * pi * spL) + 0.56 * hb * sin(4 * pi * spL) +
         0.36 * hb * sin(6 * pi * spL) + 0.25 * hhi * sin(8 * pi * spL) +
         0.16 * hhi * sin(10 * pi * spL) + 0.09 * hhi * sin(14 * pi * spL)) /
        2.42;
    double shR =
        (sin(2 * pi * spR) + 0.53 * hb * sin(4 * pi * spR) +
         0.37 * hb * sin(6 * pi * spR) + 0.22 * hhi * sin(8 * pi * spR) +
         0.15 * hhi * sin(12 * pi * spR) + 0.08 * hhi * sin(16 * pi * spR)) /
        2.35;
    double sh2L =
        (sin(2 * pi * s2L) + 0.46 * hb * sin(4 * pi * s2L) +
         0.31 * hb * sin(6 * pi * s2L) + 0.16 * hhi * sin(10 * pi * s2L)) /
        1.93;
    double sh2R =
        (sin(2 * pi * s2R) + 0.48 * hb * sin(4 * pi * s2R) +
         0.28 * hhi * sin(8 * pi * s2R) + 0.15 * hhi * sin(12 * pi * s2R)) /
        1.91;
    double sh3L =
        (sin(2 * pi * s3L) + 0.40 * hb * sin(4 * pi * s3L) +
         0.23 * hb * sin(6 * pi * s3L) + 0.11 * hhi * sin(12 * pi * s3L)) /
        1.74;
    double sh3R =
        (sin(2 * pi * s3R) + 0.39 * hb * sin(4 * pi * s3R) +
         0.24 * hb * sin(6 * pi * s3R) + 0.11 * hhi * sin(10 * pi * s3R)) /
        1.74;
    double helmSawL = vosc(spL, sdtL, 0.5, 0.5);
    double helmSawR = vosc(spR, sdtR, 0.5, 0.5);
    double helmPulseL =
        vosc(spL, sdtL, 0.76, clamp(0.18 + bowpos * 0.44, 0.08, 0.88));
    double helmPulseR =
        vosc(spR, sdtR, 0.76, clamp(0.18 + bowpos * 0.44, 0.08, 0.88));
    double helmShape = clamp(0.12 + pressure * 0.34 + rough * 0.30, 0.08, 0.68);
    double helmL = mix(helmSawL, helmPulseL, helmShape);
    double helmR = mix(helmSawR, helmPulseR, helmShape);
    double slipL = clamp(abs(helmL - strHelmPrevL) * 0.82, 0, 1);
    double slipR = clamp(abs(helmR - strHelmPrevR) * 0.82, 0, 1);
    strHelmPrevL = helmL;
    strHelmPrevR = helmR;
    strphL = wrap(spL + sdtL, 0, 1);
    strphR = wrap(spR + sdtR, 0, 1);
    str2phL = wrap(s2L + s2dtL, 0, 1);
    str2phR = wrap(s2R + s2dtR, 0, 1);
    str3phL = wrap(s3L + s3dtL, 0, 1);
    str3phR = wrap(s3R + s3dtR, 0, 1);
    double sectionBlend =
        clamp(0.10 + 0.66 * ensembleMix + ws * 0.18, 0.08, 0.96);
    double coreL = mix(shL, (shL + sh2L + sh3L) * 0.333, sectionBlend);
    double coreR = mix(shR, (shR + sh2R + sh3R) * 0.333, sectionBlend);
    double helmMix = clamp(
        0.20 + pressure * 0.30 + rough * 0.50 + bowpos * 0.08, 0.14, 0.88);
    double frictionCoreL = mix(coreL, helmL, helmMix);
    double frictionCoreR = mix(coreR, helmR, helmMix);
    double bowamt = clamp(p.bow_noise, 0, 100) * 0.01;
    double bowgain = (0.14 + 0.86 * veout) * (0.60 + 0.40 * vm);
    double bowrand = ncol * bowamt * (0.014 + 0.038 * pressure) *
                     (0.68 + 0.50 * bowpos) * bowgain;
    double fricFc = 520 + instBright * 920 + bowpos * 1550;
    double fricC = 1 - exp(-2 * pi * min(fricFc, sr * 0.30) / sr);
    double fricLpL = strFricLpL + (ncol - strFricLpL) * fricC;
    strFricLpL = fricLpL;
    double fricLpR = strFricLpR + ((-ncol) - strFricLpR) * fricC;
    strFricLpR = fricLpR;
    double fricHiL = ncol - fricLpL;
    double fricHiR = (-ncol) - fricLpR;
    double rosinCycleL = 0.32 + 0.44 * abs(helmL) + 0.72 * slipL;
    double rosinCycleR = 0.32 + 0.44 * abs(helmR) + 0.72 * slipR;
    double rosinAmt =
        rough * (0.018 + 0.095 * pressure) * (0.58 + 0.48 * bowpos);
    double rosinL = fricHiL * rosinAmt * rosinCycleL;
    double rosinR = fricHiR * rosinAmt * rosinCycleR;
    double lowScrapeL =
        sin(2 * pi * spL) * slipL * rough * (0.018 + 0.050 * instSize);
    double lowScrapeR =
        sin(2 * pi * spR) * slipR * rough * (0.018 + 0.050 * instSize);
    double stickDrive = 1.14 + pressure * 2.75 + rough * 1.85 +
                        clamp(p.str_body, 0, 100) * 0.0055;
    double stickL =
        tanh((frictionCoreL + rosinL * 0.58 + lowScrapeL) * stickDrive);
    double stickR =
        tanh((frictionCoreR + rosinR * 0.58 + lowScrapeR) * stickDrive);
    double srawL = stickL + bowrand + rosinL;
    double srawR = stickR - bowrand * 0.60 + rosinR;
    double resTime = (0.048 + 0.120 * (1 - sdamp)) * (0.82 + 0.40 * instSize);
    double rr = exp(-1 / (max(0.026, resTime) * sr));
    double ry1L = srawL * (1 - rr) * 3.15 +
                  2 * rr * cos(2 * pi * bodyRes1 / sr) * strRes1aL -
                  rr * rr * strRes1bL;
    strRes1bL = strRes1aL;
    strRes1aL = ry1L;
    double ry2L = srawL * (1 - rr) * 2.65 +
                  2 * rr * cos(2 * pi * bodyRes2 / sr) * strRes2aL -
                  rr * rr * strRes2bL;
    strRes2bL = strRes2aL;
    strRes2aL = ry2L;
    double ry1R = srawR * (1 - rr) * 3.15 +
                  2 * rr * cos(2 * pi * bodyRes1 / sr) * strRes1aR -
                  rr * rr * strRes1bR;
    strRes1bR = strRes1aR;
    strRes1aR = ry1R;
    double ry2R = srawR * (1 - rr) * 2.65 +
                  2 * rr * cos(2 * pi * bodyRes2 / sr) * strRes2aR -
                  rr * rr * strRes2bR;
    strRes2bR = strRes2aR;
    strRes2aR = ry2R;
    double bodyResL = (ry1L + ry2L * 0.58) * (0.075 + 0.135 * instSize);
    double bodyResR = (ry1R + ry2R * 0.58) * (0.075 + 0.135 * instSize);
    double bodyNorm = clamp(p.str_body, 0, 100) * 0.01;
    double sbfc = bodyFcBase * (0.64 + 0.50 * bodyNorm) *
                      (0.76 + 0.38 * bowpos) * (1 - 0.36 * sdamp) +
                  bf * 0.10;
    double sbc = 1 - exp(-2 * pi * min(max(760, sbfc), sr * 0.36) / sr);
    double sbl = strbodyL + (srawL + bodyResL - strbodyL) * sbc;
    double sbr = strbodyR + (srawR + bodyResR - strbodyR) * sbc;
    strbodyL = sbl;
    strbodyR = sbr;
    double edgeL = srawL - sbl;
    double edgeR = srawR - sbr;
    bodymix = 0.72 + bodyNorm * 0.21;
    double bowBaseL =
        sbl * bodymix +
        edgeL * (0.055 + 0.18 * bowpos + 0.10 * rough + 0.07 * vm) +
        rosinL * (0.055 + 0.16 * rough) + lowScrapeL * 0.24;
    double bowBaseR =
        sbr * bodymix +
        edgeR * (0.055 + 0.18 * bowpos + 0.10 * rough + 0.07 * vm) +
        rosinR * (0.055 + 0.16 * rough) + lowScrapeR * 0.24;
    pe = strPizzEnv;
    double se = strSpicEnv;
    me = strMarcEnv;
    if (envtrig) {
      pe = 1;
      se = 1;
      me = 1;
    }
    double pizzSec = (0.055 + pow(pdec, 1.55) * 1.35) *
                     (0.72 + 0.72 * instSize) * (1 - 0.34 * sdamp);
    double spicSec = (0.040 + 0.20 * pdec) * (0.84 + 0.32 * instSize);
    double marcSec = 0.050 + 0.16 * pdec;
    pe = pe * exp(-1 / (max(0.035, pizzSec) * sr));
    se = se * exp(-1 / (max(0.022, spicSec) * sr));
    me = me * exp(-1 / (max(0.028, marcSec) * sr));
    strPizzEnv = pe;
    strSpicEnv = se;
    strMarcEnv = me;
    tph = strTremPh;
    double tremHz = 7.2 + vibrate * 7.2;
    strTremPh = wrap(tph + tremHz / sr, 0, 1);
    double tremPulse = 0.44 + 0.56 * pow(abs(sin(2 * pi * tph)), 0.52);
    double pizzSemi =
        pow(pe, 2.4) * (0.035 + 0.075 * instBright) * (0.45 + 0.55 * patk);
    double pizzPerL = clamp(sr / max(bf * pow(2, pizzSemi / 12), 24), 2, 8190);
    double pizzPerR =
        clamp(sr / max(bf * pow(2, (pizzSemi - 0.010) / 12), 24), 2, 8190);
    double pwgL = strPizzWGL.read(pizzPerL);
    double pwgR = strPizzWGR.read(pizzPerR);
    double pizzDampCoef = clamp(
        0.10 + instBright * 0.24 + patk * 0.16 - sdamp * 0.10, 0.07, 0.46);
    double pizzFiltL = strPizzDampL + (pwgL - strPizzDampL) * pizzDampCoef;
    double pizzFiltR = strPizzDampR + (pwgR - strPizzDampR) * pizzDampCoef;
    strPizzDampL = pizzFiltL;
    strPizzDampR = pizzFiltR;
    double pizzFb = clamp(
        0.938 + pdec * 0.050 + instSize * 0.005 - sdamp * 0.022, 0.915, 0.995);
    double pizzExcL = (ncol * 0.11 + sin(2 * pi * spL) * 0.13 + helmL * 0.07) *
                      envtrig * (0.52 + 0.66 * patk) * (0.68 + 0.44 * vm);
    double pizzExcR =
        (-ncol * 0.085 + sin(2 * pi * spR) * 0.12 + helmR * 0.065) * envtrig *
        (0.52 + 0.66 * patk) * (0.68 + 0.44 * vm);
    strPizzWGL.write(pizzExcL + pizzFiltL * pizzFb);
    strPizzWGR.write(pizzExcR + pizzFiltR * pizzFb);
    double pizzBodyFc = 520 + instBright * 1750 + patk * 950;
    double pizzBodyC = 1 - exp(-2 * pi * min(pizzBodyFc, sr * 0.30) / sr);
    double pbodyL = strPizzBodyL + (pwgL - strPizzBodyL) * pizzBodyC;
    strPizzBodyL = pbodyL;
    double pbodyR = strPizzBodyR + (pwgR - strPizzBodyR) * pizzBodyC;
    strPizzBodyR = pbodyR;
    double pizzClickL =
        ncol * pow(pe, 4.5) * patk * (0.010 + 0.020 * instBright);
    double pizzClickR =
        -ncol * pow(pe, 4.5) * patk * (0.008 + 0.017 * instBright);
    double pizzWoodAmt = 0.16 + 0.34 * instSize;
    double pizzL =
        (pwgL * (0.70 + 0.18 * instBright) + pbodyL * pizzWoodAmt) * pe +
        pizzClickL;
    double pizzR =
        (pwgR * (0.70 + 0.18 * instBright) + pbodyR * pizzWoodAmt) * pe +
        pizzClickR;
    double spicL =
        (bowBaseL * (0.76 + 0.24 * pressure) + ncol * 0.026 * patk) * se;
    double spicR =
        (bowBaseR * (0.76 + 0.24 * pressure) - ncol * 0.021 * patk) * se;
    double marcAtkL =
        (ncol * 0.020 + coreL * 0.24) * me * (0.38 + 0.62 * pressure);
    double marcAtkR =
        (-ncol * 0.016 + coreR * 0.24) * me * (0.38 + 0.62 * pressure);
    double marcL = bowBaseL + marcAtkL;
    double marcR = bowBaseR + marcAtkR;
    double susL = bowBaseL;
    double susR = bowBaseR;
    double tremL = bowBaseL * tremPulse +
                   (bowrand + rosinL) * (0.18 + 0.34 * (1 - tremPulse));
    double tremR = bowBaseR * tremPulse +
                   (-bowrand + rosinR) * (0.14 + 0.28 * (1 - tremPulse));
    double artL =
        susL * aSus + tremL * aTre + pizzL * aPiz + spicL * aSpi + marcL * aMar;
    double artR =
        susR * aSus + tremR * aTre + pizzR * aPiz + spicR * aSpi + marcR * aMar;
    double smix = clamp(p.str_mix, 0, 100) * 0.01;
    strL = artL * smix * 0.70 * rangeGate;
    strR = artR * smix * 0.70 * rangeGate;
  }
  double brsig = 0;
  if (p.brass_mix > 0.001) {
    double brxL = clamp(p.lip_tension, 0, 100) * 0.01;
    double brxF = clamp(p.formant, 0, 100) * 0.01;
    double brxBT = clamp(p.bore_tone, 0, 100) * 0.01;
    double brxBF = clamp(p.bore_formant, 0, 100) * 0.01;
    double brxQ = clamp(p.bore_q, 0, 100) * 0.01;
    double brxE = clamp(p.bore_edge, 0, 100) * 0.01;
    double brxN = clamp(p.bore_noise, 0, 100) * 0.01;
    double brxG = clamp(veout * vscale, 0, 1);
    double bp = brph;
    double bp2 = brph2;
    double brxDet = 1.00025 + brxE * 0.00175 + brxF * 0.00065;
    double bdt = clamp(bf / sr, 0.0000001, 0.45);
    double bdt2 = clamp((bf * brxDet) / sr, 0.0000001, 0.45);
    brph = wrap(bp + bdt, 0, 1);
    brph2 = wrap(bp2 + bdt2, 0, 1);
    double brxNas = clamp((brxBF - 0.60) * 2.5, 0, 1);
    double brxH1 = 1.18 - 0.64 * brxF - 0.28 * brxNas;
    double brxH2 = 0.22 + 0.66 * brxF + 0.22 * brxNas;
    double brxH3 = 0.10 + 0.50 * brxL + 0.16 * brxNas;
    double brxH4 = 0.035 + 0.38 * brxE + 0.18 * brxF;
    double brxH5 = 0.018 + 0.28 * brxL * brxF + 0.16 * brxNas;
    double brxH6 = 0.010 + 0.18 * brxE * brxF;
    double brxH7 = 0.005 + 0.13 * brxNas;
    double brxBuzz = sin(2 * pi * bp) * brxH1 + sin(4 * pi * bp) * brxH2 +
                     sin(6 * pi * bp) * brxH3 + sin(8 * pi * bp) * brxH4 +
                     sin(10 * pi * bp) * brxH5 + sin(12 * pi * bp) * brxH6 +
                     sin(14 * pi * bp) * brxH7;
    double brxBuzz2 = sin(2 * pi * bp2) * (0.72 - 0.24 * brxF) +
                      sin(4 * pi * bp2) * (0.20 + 0.42 * brxF) +
                      sin(6 * pi * bp2) * (0.08 + 0.28 * brxL) +
                      sin(10 * pi * bp2) * (0.03 + 0.20 * brxE);
    double brxDrive = 0.90 + brxL * 1.55 + brxE * 0.42;
    double brxWave =
        tanh((brxBuzz * 0.74 + brxBuzz2 * (0.20 + 0.30 * brxE)) * brxDrive);
    double brxBreath = clamp(p.breath, 0, 100) * 0.0042 * (0.26 + 0.74 * vm);
    double brxAir =
        ncol * brxBreath * (0.55 + 1.25 * feout) * (0.45 + 0.55 * brxE) * brxG;
    double brxRaw = brxWave * (0.92 - 0.12 * brxNas) + brxAir;
    double brxFC1 =
        230 + brxF * 4200 + feout * (650 + 2500 * brxL) * (0.42 + 0.58 * vm);
    double brxFC2 = brxFC1 * (1.48 + 0.82 * brxBF);
    double bc1 = 1 - exp(-2 * pi * min(brxFC1, sr * 0.31) / sr);
    double bc2 = 1 - exp(-2 * pi * min(brxFC2, sr * 0.42) / sr);
    double lp1 = brlp + (brxRaw - brlp) * bc1;
    brlp = lp1;
    double lp2 = brlp2 + (brxRaw - brlp2) * bc2;
    brlp2 = lp2;
    double brxBand = lp2 - lp1;
    double brxHigh = brxRaw - lp2;
    double brxLowW = 0.76 + (1 - brxF) * 0.54 + (1 - brxBT) * 0.24;
    double brxMidW = 0.42 + brxF * 1.34 + brxBF * 0.30;
    double brxHighW = 0.05 + brxE * 0.74 + brxNas * 0.48;
    double brxAtk = brxHigh * (0.14 + 0.70 * brxE) * (0.35 + 1.20 * feout) *
                    (0.36 + 0.64 * vm);
    double brtone =
        lp1 * brxLowW + brxBand * brxMidW + brxHigh * brxHighW + brxAtk;
    brsig = tanh(brtone * (0.76 + 0.34 * brxL + 0.24 * feout)) *
            clamp(p.brass_mix, 0, 100) * 0.01 * 0.62 * brxG;
  }
  double boreSig = 0;
  if (p.bore_mix > 0.001) {
    double bm = clamp(p.bore_mix, 0, 100) * 0.01;
    double bt = clamp(p.bore_tone, 0, 100) * 0.01;
    double bfom = clamp(p.bore_formant, 0, 100) * 0.01;
    double bq = clamp(p.bore_q, 0, 100) * 0.01;
    be = clamp(p.bore_edge, 0, 100) * 0.01;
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
  if (p.perc_mix > 0.001) {
    double pe2 = percenv;
    double pne = percnenv;
    if (envtrig) {
      pe2 = 1;
      pne = 1;
    }
    double pcd = 0.035 + 3.2 * pow(clamp(p.perc_decay, 0, 100) * 0.01, 1.5);
    pe2 = pe2 * exp(-1 / (pcd * sr));
    pne = pne * exp(-1 / (max(0.015, pcd * 0.38) * sr));
    percenv = pe2;
    percnenv = pne;
    double pt = clamp(p.perc_tone, 0, 100) * 0.01;
    pm = clamp(p.perc_metal, 0, 100) * 0.01;
    double pdrop = clamp(p.perc_drop, 0, 100) * 0.01;
    double pp1 = percph1;
    double pp2 = percph2;
    double psemi = pdrop * 30 * pe2;
    double pcf = bf * pow(2, psemi / 12);
    double pcdt = clamp(pcf / sr, 0.0000001, 0.45);
    double pcdt2 = clamp(pcf * (1.45 + 2.8 * pm) / sr, 0.0000001, 0.45);
    percph1 = wrap(pp1 + pcdt, 0, 1);
    percph2 = wrap(pp2 + pcdt2, 0, 1);
    double pbody = sin(2 * pi * pp1) * (0.82 - 0.24 * pm) +
                   sin(2 * pi * pp2) * (0.14 + 0.62 * pm) +
                   sin(2 * pi * wrap(pp2 * 1.73, 0, 1)) * 0.18 * pm;
    pnoise =
        ncol * pne * clamp(p.perc_noise, 0, 100) * 0.0065 * (0.45 + 0.75 * pt);
    percSig =
        tanh((pbody * pe2 * (0.72 + 0.52 * pt) + pnoise) * (1.0 + pm * 0.9)) *
        clamp(p.perc_mix, 0, 100) * 0.01 * (0.52 + 0.58 * vm);
  }
  double fxSig = 0;
  if (p.fx_mix > 0.001) {
    double fxe = fxenv;
    if (envtrig)
      fxe = 1;
    double fxd = 0.025 + 5.0 * pow(clamp(p.fx_decay, 0, 100) * 0.01, 1.45);
    fxe = fxe * exp(-1 / (fxd * sr));
    fxenv = fxe;
    double ftp = clamp(p.fx_type, 0, 100);
    double fxt = clamp(p.fx_tone, 0, 100) * 0.01;
    double fxr = clamp(p.fx_rate, 0, 100) * 0.01;
    double fxn = clamp(p.fx_noise, 0, 100) * 0.01;
    fmp = fxmodph;
    fxmodph = wrap(fmp + (0.2 + 16 * fxr) / sr, 0, 1);
    double modv = sin(2 * pi * fmp);
    double fp1 = fxph1;
    double fp2 = fxph2;
    double f1hz = 180 + fxt * 1800;
    double f2hz = 320 + fxt * 3200;
    fxph1 = wrap(fp1 + min(f1hz / sr, 0.45), 0, 1);
    fxph2 = wrap(fp2 + min(f2hz / sr, 0.45), 0, 1);
    double nraw = ncol;
    double flpc = 1 - exp(-2 * pi * (180 + fxt * 6200) / sr);
    double flp = fxlp + (nraw - fxlp) * flpc;
    fxlp = flp;
    double fhigh = nraw - flp;
    double fxs = 0;
    if (ftp < 12.5)
      fxs = fhigh * fxe * (0.3 + 0.9 * fxn);
    if ((ftp >= 12.5) && (ftp < 25))
      fxs = (flp * 0.72 + nraw * 0.18) * max(veout, fxe) * (0.4 + 0.8 * fxn);
    if ((ftp >= 25) && (ftp < 37.5))
      fxs = flp * (0.42 + 0.48 * (0.5 + 0.5 * modv)) * max(veout, 0.25) *
            (0.5 + 0.7 * fxn);
    if ((ftp >= 37.5) && (ftp < 50))
      fxs =
          sin(2 * pi * fp2 + fxe * (8 + 24 * fxr)) * fxe * (0.75 + 0.25 * modv);
    if ((ftp >= 50) && (ftp < 62.5))
      fxs = (sin(2 * pi * fp1) + sin(2 * pi * fp2) * 0.74) *
            (0.35 + 0.65 * (modv > 0)) * max(veout, fxe) * 0.64;
    if ((ftp >= 62.5) && (ftp < 75))
      fxs = (flp * fxn + sin(2 * pi * fp1) * 0.42) * (0.30 + 0.70 * abs(modv)) *
            max(veout, fxe);
    if ((ftp >= 75) && (ftp < 87.5))
      fxs = nraw *
            (0.18 + 0.82 *
                        abs(sin(2 * pi * fmp * 3.7) + sin(2 * pi * fmp * 5.3)) *
                        0.35) *
            max(veout, fxe) * fxn;
    if (ftp >= 87.5)
      fxs =
          (nraw * 0.92 + sin(2 * pi * fp1) * 0.58) * fxe * (0.65 + 0.65 * fxn);
    fxSig = tanh(fxs * (1.1 + fxt * 0.7)) * clamp(p.fx_mix, 0, 100) * 0.01;
  }
  double ensL = 0;
  double ensR = 0;
  if (p.ens_mix > 0.001) {
    double em = clamp(p.ens_mix, 0, 100) * 0.01;
    double ecol = clamp(p.ens_color, 0, 100) * 0.01;
    double efrm = clamp(p.ens_formant, 0, 100) * 0.01;
    double edet = 0.03 + clamp(p.ens_detune, 0, 100) * 0.0024;
    double ewid = clamp(p.ens_width, 0, 100) * 0.01;
    double eair = clamp(p.ens_air, 0, 100) * 0.01;
    double edrv = clamp(p.ens_drive, 0, 100) * 0.01;
    double eoct = (clamp(p.ens_octave, 0, 100) - 50) * 0.24;
    double en = nn + eoct;
    ep1 = ensph1;
    ep2 = ensph2;
    double ep3 = ensph3;
    double ep4 = ensph4;
    double ep5 = ensph5;
    double ep6 = ensph6;
    double edt1 = clamp(mtof(en - edet * 1.6) / sr, 0.0000001, 0.45);
    double edt2 = clamp(mtof(en - edet * 0.6) / sr, 0.0000001, 0.45);
    double edt3 = clamp(mtof(en) / sr, 0.0000001, 0.45);
    double edt4 = clamp(mtof(en + edet * 0.6) / sr, 0.0000001, 0.45);
    double edt5 = clamp(mtof(en + edet * 1.6) / sr, 0.0000001, 0.45);
    double edt6 = clamp(mtof(en + 12) / sr, 0.0000001, 0.45);
    double ev1 = vosc(ep1, edt1, 0.30 + 0.35 * ecol, 0.5);
    double ev2 = vosc(ep2, edt2, 0.30 + 0.35 * ecol, 0.5);
    double ev3 = vosc(ep3, edt3, 0.25 + 0.40 * ecol, 0.5);
    double ev4 = vosc(ep4, edt4, 0.30 + 0.35 * ecol, 0.5);
    double ev5 = vosc(ep5, edt5, 0.30 + 0.35 * ecol, 0.5);
    double ev6 = vosc(ep6, edt6, 0.20 + 0.28 * ecol, 0.5);
    ensph1 = wrap(ep1 + edt1, 0, 1);
    ensph2 = wrap(ep2 + edt2, 0, 1);
    ensph3 = wrap(ep3 + edt3, 0, 1);
    ensph4 = wrap(ep4 + edt4, 0, 1);
    ensph5 = wrap(ep5 + edt5, 0, 1);
    ensph6 = wrap(ep6 + edt6, 0, 1);
    double eform = sin(2 * pi * ep3) * 0.38 + sin(4 * pi * ep3) * 0.24 * efrm +
                   sin(6 * pi * ep3) * 0.16 * efrm;
    double ecore = (ev2 + ev3 + ev4) * 0.26 + eform * (0.18 + 0.34 * efrm) +
                   ev6 * 0.08 * ecol;
    ensL = ecore + (ev1 - ev5) * 0.18 * ewid + ncol * eair * 0.00035;
    ensR = ecore + (ev5 - ev1) * 0.18 * ewid + ncol * eair * 0.00030;
    double ed = 1 + edrv * 4.8;
    ensL = mix(ensL, tanh(ensL * ed) * (1 + edrv * 0.18), edrv * 0.76) * em *
           veout * vscale;
    ensR = mix(ensR, tanh(ensR * ed) * (1 + edrv * 0.18), edrv * 0.76) * em *
           veout * vscale;
  }
  double voiceL = 0;
  double voiceR = 0;
  if (p.voice_mix > 0.001) {
    double vmix = clamp(p.voice_mix, 0, 100) * 0.01;
    double vv = clamp(p.voice_vowel, 0, 4);
    double vwa = clamp(1 - abs(vv - 0), 0, 1);
    double vo = clamp(1 - abs(vv - 1), 0, 1);
    double vu = clamp(1 - abs(vv - 2), 0, 1);
    double vee = clamp(1 - abs(vv - 3), 0, 1);
    double vii = clamp(1 - abs(vv - 4), 0, 1);
    double vf1 = 800 * vwa + 500 * vo + 350 * vu + 450 * vee + 300 * vii;
    double vf2 = 1150 * vwa + 900 * vo + 700 * vu + 1900 * vee + 2300 * vii;
    double vf3 = 2900 * vwa + 2600 * vo + 2400 * vu + 2600 * vee + 3000 * vii;
    double vfshift = (clamp(p.voice_formant_shift, 0, 100) - 50) * 0.24;
    double vsize = clamp(p.voice_size, 0, 100) * 0.01;
    double sizeSemi = (0.5 - vsize) * 10.0;
    double formRatio = pow(2, (vfshift + sizeSemi) / 12);
    vf1 = clamp(vf1 * formRatio, 160, min(1600, sr * 0.12));
    vf2 = clamp(vf2 * formRatio, 350, min(3800, sr * 0.20));
    vf3 = clamp(vf3 * formRatio, 900, min(5200, sr * 0.28));
    double vpsemi = (clamp(p.voice_pitch, 0, 100) - 50) * 0.24;
    double vwid = clamp(p.voice_width, 0, 100) * 0.01;
    double vhum = clamp(p.voice_humanize, 0, 100) * 0.01;
    double vbreath = clamp(p.voice_breath, 0, 100) * 0.01;
    double vair = clamp(p.voice_air, 0, 100) * 0.01;
    double vh = voiceHumPh;
    voiceHumPh = wrap(vh + (0.22 + vhum * 0.84) / sr, 0, 1);
    double humL = sin(2 * pi * vh) * vhum * 0.075;
    double humR = sin(2 * pi * vh + 2.07) * vhum * 0.075;
    double det = 0.018 + vwid * 0.15;
    double vn = base + vpsemi;
    double vd1 = clamp(mtof(vn - det + humL) / sr, 0.0000001, 0.45);
    double vd2 = clamp(mtof(vn + humR * 0.42) / sr, 0.0000001, 0.45);
    double vd3 = clamp(mtof(vn + det + humR) / sr, 0.0000001, 0.45);
    double vp1 = voiceph1;
    double vp2 = voiceph2;
    double vp3 = voiceph3;
    double duty = clamp(0.34 + (0.5 - vsize) * 0.16, 0.20, 0.52);
    double vs1 = vosc(vp1, vd1, duty, 0.5);
    double vs2 = vosc(vp2, vd2, duty * 0.96, 0.5);
    double vs3 = vosc(vp3, vd3, duty * 1.04, 0.5);
    voiceph1 = wrap(vp1 + vd1, 0, 1);
    voiceph2 = wrap(vp2 + vd2, 0, 1);
    voiceph3 = wrap(vp3 + vd3, 0, 1);
    double vsrcL =
        vs2 * 0.52 + vs1 * (0.24 + 0.22 * vwid) + vs3 * (0.10 + 0.08 * vwid);
    double vsrcR =
        vs2 * 0.52 + vs3 * (0.24 + 0.22 * vwid) + vs1 * (0.10 + 0.08 * vwid);
    airFc = 3200 + vair * 5200;
    airC = 1 - exp(-2 * pi * min(airFc, sr * 0.34) / sr);
    airLpL = voiceAirLpL + (ncol - voiceAirLpL) * airC;
    voiceAirLpL = airLpL;
    airLpR = voiceAirLpR + ((-ncol) - voiceAirLpR) * airC;
    voiceAirLpR = airLpR;
    double airHiL = ncol - airLpL;
    double airHiR = (-ncol) - airLpR;
    vsrcL = vsrcL + ncol * vbreath * 0.020 + airHiL * vair * 0.018;
    vsrcR = vsrcR - ncol * vbreath * 0.017 + airHiR * vair * 0.016;
    double vbw1 = 70 + vbreath * 90;
    double vbw2 = 95 + vbreath * 120;
    double vbw3 = 130 + vair * 150;
    double vr1 = exp(-pi * vbw1 / sr);
    double vr2 = exp(-pi * vbw2 / sr);
    double vr3 = exp(-pi * vbw3 / sr);
    double a11 = 2 * vr1 * cos(2 * pi * vf1 / sr);
    double a12 = -vr1 * vr1;
    double a21 = 2 * vr2 * cos(2 * pi * vf2 / sr);
    double a22 = -vr2 * vr2;
    double a31 = 2 * vr3 * cos(2 * pi * vf3 / sr);
    double a32 = -vr3 * vr3;
    double y1L = vsrcL * (1 - vr1) * 0.78 + a11 * vf1aL + a12 * vf1bL;
    vf1bL = vf1aL;
    vf1aL = y1L;
    double y2L = vsrcL * (1 - vr2) * 0.72 + a21 * vf2aL + a22 * vf2bL;
    vf2bL = vf2aL;
    vf2aL = y2L;
    double y3L = vsrcL * (1 - vr3) * 0.56 + a31 * vf3aL + a32 * vf3bL;
    vf3bL = vf3aL;
    vf3aL = y3L;
    double y1R = vsrcR * (1 - vr1) * 0.78 + a11 * vf1aR + a12 * vf1bR;
    vf1bR = vf1aR;
    vf1aR = y1R;
    double y2R = vsrcR * (1 - vr2) * 0.72 + a21 * vf2aR + a22 * vf2bR;
    vf2bR = vf2aR;
    vf2aR = y2R;
    double y3R = vsrcR * (1 - vr3) * 0.56 + a31 * vf3aR + a32 * vf3bR;
    vf3bR = vf3aR;
    vf3aR = y3R;
    double g1 = 0.86 + 0.20 * (vwa + vo);
    double g2 = 0.64 + 0.34 * (vee + vii);
    double g3 = 0.38 + 0.20 * (vii + vwa);
    double vfL = y1L * g1 + y2L * g2 + y3L * g3;
    double vfR = y1R * g1 + y2R * g2 + y3R * g3;
    voiceL = tanh(vfL * 1.72) * 0.58 * vmix * veout * vscale;
    voiceR = tanh(vfR * 1.72) * 0.58 * vmix * veout * vscale;
  }
  double timpSig = 0;
  if (p.timp_mix > 0.001) {
    double te = timpenv;
    double tm = timpmallet;
    if (envtrig) {
      te = 1;
      tm = 1;
    }
    double td = 0.30 + 4.4 * pow(clamp(p.timp_decay, 0, 100) * 0.01, 1.45);
    te = te * exp(-1 / (td * sr));
    tm = tm * exp(-1 / (0.022 * sr));
    timpenv = te;
    timpmallet = tm;
    double tdrop = clamp(p.timp_drop, 0, 100) * 0.24 * te;
    double tf = bf * pow(2, tdrop / 12);
    double tmet = clamp(p.timp_metal, 0, 100) * 0.01;
    double tbody = clamp(p.timp_body, 0, 100) * 0.01;
    double tp1 = timpph1;
    double tp2 = timpph2;
    double tp3 = timpph3;
    double td1 = clamp(tf / sr, 0.0000001, 0.45);
    double td2 = clamp(tf * (1.47 + 0.20 * tmet) / sr, 0.0000001, 0.45);
    double td3 = clamp(tf * (2.19 + 0.44 * tmet) / sr, 0.0000001, 0.45);
    timpph1 = wrap(tp1 + td1, 0, 1);
    timpph2 = wrap(tp2 + td2, 0, 1);
    timpph3 = wrap(tp3 + td3, 0, 1);
    double tmem = sin(2 * pi * tp1) * (0.88 + 0.34 * tbody) +
                  sin(2 * pi * tp2) * (0.14 + 0.30 * tmet) +
                  sin(2 * pi * tp3) * (0.05 + 0.24 * tmet);
    double tsub = sin(pi * tp1) * clamp(p.timp_sub, 0, 100) * 0.0046;
    double tmal = ncol * tm * clamp(p.timp_mallet, 0, 100) * 0.0072;
    double traw = (tmem * te + tsub * te + tmal) * (0.55 + 0.70 * vm);
    double tdrv = clamp(p.timp_drive, 0, 100) * 0.01;
    traw = mix(traw, tanh(traw * (1 + tdrv * 6.2)) * (1 + tdrv * 0.22),
               tdrv * 0.88);
    timpSig = traw * clamp(p.timp_mix, 0, 100) * 0.01;
  }
  double impL = 0;
  double impR = 0;
  if (p.impact_mix > 0.001) {
    double it = impShotT;
    double exAmt = clamp(p.impact_transient, 0, 100) * 0.01;
    double massAmt = clamp(p.impact_spectral, 0, 100) * 0.01;
    double roomAmt = clamp(p.impact_residual, 0, 100) * 0.01;
    double brassAmt = clamp(p.impact_brass, 0, 100) * 0.01;
    double stringAmt = clamp(p.impact_strings, 0, 100) * 0.01;
    double hiAmt = clamp(p.impact_choir, 0, 100) * 0.01;
    double percAmt = clamp(p.impact_noise, 0, 100) * 0.01;
    double lowAmt = clamp(p.impact_sub, 0, 100) * 0.01;
    double widthAmt = clamp(p.impact_width, 0, 100) * 0.01;
    double drv0 = clamp(p.impact_drive, 0, 100) * 0.01;
    double biteAmt = clamp(p.impact_bite, 0, 100) * 0.01;
    double stackAmt = clamp(p.impact_stack, 0, 100) * 0.01;
    double decayAmt = clamp(p.impact_decay, 0, 100) * 0.01;
    double clusterAmt = clamp(p.impact_cluster, 0, 100) * 0.01;
    double snapAmt = clamp(p.impact_snap, 0, 100) * 0.01;
    double bodyAmt = clamp(p.impact_body, 0, 100) * 0.01;
    if (envtrig) {
      it = 0;
      hitImpEnv = 1;
      hitCrackEnv = 1;
      hitBiteEnv = 1;
    }
    double hImp =
        hitImpEnv * exp(-1 / (max(0.00012, 0.00024 - 0.00007 * exAmt) * sr));
    double hCr =
        hitCrackEnv * exp(-1 / (max(0.0015, 0.0035 - 0.0010 * exAmt) * sr));
    double hBi =
        hitBiteEnv * exp(-1 / (max(0.0045, 0.0105 - 0.0020 * exAmt) * sr));
    hitImpEnv = hImp;
    hitCrackEnv = hCr;
    hitBiteEnv = hBi;
    double rootHz = max(18, bf);
    double shotDur = 0.125 + 0.135 * decayAmt;
    double active = it < shotDur;
    if (active) {
      double pEx = 2 * pi * rootHz * it;
      double crackTone =
          (sin(pEx * 14.0 + 0.21) * 0.30 + sin(pEx * 20.0 + 1.19) * 0.27 +
           sin(pEx * 28.0 + 2.31) * 0.22 + sin(pEx * 34.0 + 0.74) * 0.13);
      double biteTone =
          (sin(pEx * 4.0 + 0.34) * 0.28 + sin(pEx * 5.9932 + 1.42) * 0.26 +
           sin(pEx * 8.0 + 2.47) * 0.22);
      double irregular = ncol * hCr * percAmt * 0.012;
      double srcMain = (hImp * (1.22 + 0.62 * vm) +
                        hCr * crackTone * (0.66 + 0.58 * snapAmt) +
                        hBi * biteTone * (0.42 + 0.50 * biteAmt) + irregular) *
                       exAmt;
      double flashEnv = exp(-it / (0.0055 + 0.0045 * snapAmt));
      double flashTone = (sin(2 * pi * 4200 * it + 0.17) * 0.26 +
                          sin(2 * pi * 5800 * it + 1.08) * 0.34 +
                          sin(2 * pi * 7400 * it + 2.16) * 0.30 +
                          sin(2 * pi * 9100 * it + 0.69) * 0.16) *
                         flashEnv * exAmt * (0.62 + 0.48 * snapAmt) *
                         (0.72 + 0.38 * hiAmt);
      double m3 = 1.189207;
      double p5 = 1.498307;
      double m6 = 1.681793;
      double fL1 = clamp(rootHz * 0.50, 24, sr * 0.18);
      double fL2 = clamp(rootHz * 0.75, 30, sr * 0.18);
      double fL3 = clamp(rootHz * 1.00, 36, sr * 0.18);
      double dLo = 0.050 + 0.055 * decayAmt + 0.018 * massAmt;
      double rLo = exp(-1 / (dLo * sr));
      double rrLo = rLo * rLo;
      double aL1 = 2 * rLo * cos(2 * pi * fL1 / sr);
      double aL2 = 2 * rLo * cos(2 * pi * fL2 / sr);
      double aL3 = 2 * rLo * cos(2 * pi * fL3 / sr);
      double lo1 = srcMain * 0.075 + aL1 * hitLo1a - rrLo * hitLo1b;
      hitLo1b = hitLo1a;
      hitLo1a = lo1;
      double lo2 = srcMain * 0.068 + aL2 * hitLo2a - rrLo * hitLo2b;
      hitLo2b = hitLo2a;
      hitLo2a = lo2;
      double lo3 = srcMain * 0.060 + aL3 * hitLo3a - rrLo * hitLo3b;
      hitLo3b = hitLo3a;
      hitLo3a = lo3;
      double lowSec = (lo1 * 0.44 + lo2 * 0.34 + lo3 * 0.26) * lowAmt *
                      (0.44 + 0.34 * bodyAmt) * (0.66 + 0.36 * massAmt);
      double fB1 = clamp(rootHz * 2.0, 80, sr * 0.26);
      double fB2 = clamp(rootHz * 2.0 * m3, 90, sr * 0.26);
      double fB3 = clamp(rootHz * 2.0 * p5, 110, sr * 0.28);
      double fB4 = clamp(rootHz * 4.0 * m6, 150, sr * 0.30);
      double dBr = 0.034 + 0.040 * decayAmt + 0.016 * massAmt;
      double rBr = exp(-1 / (dBr * sr));
      double rrBr = rBr * rBr;
      double aB1 = 2 * rBr * cos(2 * pi * fB1 / sr);
      double aB2 = 2 * rBr * cos(2 * pi * fB2 / sr);
      double aB3 = 2 * rBr * cos(2 * pi * fB3 / sr);
      double aB4 = 2 * rBr * cos(2 * pi * fB4 / sr);
      double brSrc = srcMain * (0.86 + 0.34 * biteAmt);
      double br1 = brSrc * 0.070 + aB1 * hitBr1a - rrBr * hitBr1b;
      hitBr1b = hitBr1a;
      hitBr1a = br1;
      double br2 = brSrc * 0.068 + aB2 * hitBr2a - rrBr * hitBr2b;
      hitBr2b = hitBr2a;
      hitBr2a = br2;
      double br3 = brSrc * 0.066 + aB3 * hitBr3a - rrBr * hitBr3b;
      hitBr3b = hitBr3a;
      hitBr3a = br3;
      double br4 = brSrc * 0.058 + aB4 * hitBr4a - rrBr * hitBr4b;
      hitBr4b = hitBr4a;
      hitBr4a = br4;
      double brMixHit = (br1 * 0.42 + br2 * 0.46 + br3 * 0.52 + br4 * 0.40);
      double brSoft = tanh(brMixHit * (1.10 + 0.25 * biteAmt));
      double brassSec = mix(brMixHit, brSoft, 0.24 + 0.10 * biteAmt) *
                        brassAmt * (0.72 + 0.42 * massAmt);
      double fS1 = clamp(rootHz * 4.0, 180, sr * 0.32);
      double fS2 = clamp(rootHz * 4.0 * m3, 200, sr * 0.32);
      double fS3 = clamp(rootHz * 4.0 * p5, 220, sr * 0.34);
      double fS4 = clamp(rootHz * 4.0 * m6, 240, sr * 0.34);
      double dSt = 0.024 + 0.028 * decayAmt + 0.010 * massAmt;
      double rSt = exp(-1 / (dSt * sr));
      double rrSt = rSt * rSt;
      double aS1 = 2 * rSt * cos(2 * pi * fS1 / sr);
      double aS2 = 2 * rSt * cos(2 * pi * fS2 / sr);
      double aS3 = 2 * rSt * cos(2 * pi * fS3 / sr);
      double aS4 = 2 * rSt * cos(2 * pi * fS4 / sr);
      double stDelay = max(0, it - 0.00075);
      double stGate = it >= 0.00075;
      double stAtkEnv = exp(-stDelay / (0.0038 + 0.0022 * decayAmt)) * stGate;
      double stringAttack = (sin(2 * pi * 4700 * stDelay + 0.23) * 0.26 +
                             sin(2 * pi * 6500 * stDelay + 1.19) * 0.30 +
                             sin(2 * pi * 8400 * stDelay + 2.26) * 0.20) *
                            stAtkEnv * stringAmt * (0.72 + 0.58 * snapAmt) *
                            exAmt;
      double stEx =
          srcMain * 0.42 + stringAttack * 0.64 +
          stGate * exp(-stDelay / 0.0040) *
              (sin(2 * pi * 5400 * stDelay + 0.31) * 0.10 + ncol * 0.006);
      double st1 = stEx * 0.052 + aS1 * hitSt1a - rrSt * hitSt1b;
      hitSt1b = hitSt1a;
      hitSt1a = st1;
      double st2 = stEx * 0.050 + aS2 * hitSt2a - rrSt * hitSt2b;
      hitSt2b = hitSt2a;
      hitSt2a = st2;
      double st3 = stEx * 0.048 + aS3 * hitSt3a - rrSt * hitSt3b;
      hitSt3b = hitSt3a;
      hitSt3a = st3;
      double st4 = stEx * 0.046 + aS4 * hitSt4a - rrSt * hitSt4b;
      hitSt4b = hitSt4a;
      hitSt4a = st4;
      double stringSec = (st1 * 0.34 + st2 * 0.40 + st3 * 0.46 + st4 * 0.44) *
                         stringAmt * (0.66 + 0.46 * massAmt);
      double fH1 = clamp(rootHz * 14.0, 3000, sr * 0.36);
      double fH2 = clamp(rootHz * 20.0, 4300, sr * 0.38);
      double fH3 = clamp(rootHz * 28.0, 6100, sr * 0.40);
      double dHi = 0.014 + 0.016 * decayAmt + 0.008 * massAmt;
      double rHi = exp(-1 / (dHi * sr));
      double rrHi = rHi * rHi;
      double aH1 = 2 * rHi * cos(2 * pi * fH1 / sr);
      double aH2 = 2 * rHi * cos(2 * pi * fH2 / sr);
      double aH3 = 2 * rHi * cos(2 * pi * fH3 / sr);
      double hiSrc =
          (srcMain * 0.46 + hCr * crackTone * (0.76 + 0.48 * snapAmt)) * hiAmt;
      double hi1 = hiSrc * 0.040 + aH1 * hitHi1a - rrHi * hitHi1b;
      hitHi1b = hitHi1a;
      hitHi1a = hi1;
      double hi2 = hiSrc * 0.038 + aH2 * hitHi2a - rrHi * hitHi2b;
      hitHi2b = hitHi2a;
      hitHi2a = hi2;
      double hi3 = hiSrc * 0.036 + aH3 * hitHi3a - rrHi * hitHi3b;
      hitHi3b = hitHi3a;
      hitHi3a = hi3;
      double highSec = (hi1 * 0.50 + hi2 * 0.62 + hi3 * 0.54) * hiAmt *
                       (0.76 + 0.58 * snapAmt) * (0.72 + 0.44 * massAmt);
      double reedSel = clamp(1 - abs(clusterAmt - 0.22) / 0.28, 0, 1);
      double pipeSel = clamp((clusterAmt - 0.62) / 0.38, 0, 1);
      double reedT = max(0, it - 0.0009);
      double reedGate = it >= 0.0009;
      double reedEnv = (1 - exp(-reedT / 0.00055)) *
                       exp(-reedT / (0.020 + 0.016 * decayAmt)) * reedGate;
      double reedF = clamp(rootHz * 6.0, 900, sr * 0.26);
      double reedSec = (sin(2 * pi * reedF * reedT + 0.19) * 0.46 +
                        sin(2 * pi * reedF * 2.01 * reedT + 1.13) * 0.28 +
                        sin(2 * pi * reedF * 3.02 * reedT + 2.21) * 0.16) *
                       reedEnv * hiAmt * reedSel * (0.54 + 0.46 * massAmt);
      double pipeT = max(0, it - 0.0005);
      double pipeGate = it >= 0.0005;
      double pipeEnv = (1 - exp(-pipeT / 0.00030)) *
                       exp(-pipeT / (0.024 + 0.020 * decayAmt)) * pipeGate;
      double pipeF1 = clamp(rootHz * 8.0, 1800, sr * 0.30);
      double pipeF2 = clamp(rootHz * 12.0, 2800, sr * 0.34);
      double pipeF3 = clamp(rootHz * 16.0, 3900, sr * 0.38);
      double pipeSec = (sin(2 * pi * pipeF1 * pipeT + 0.27) * 0.38 +
                        sin(2 * pi * pipeF2 * pipeT + 1.31) * 0.30 +
                        sin(2 * pi * pipeF3 * pipeT + 2.43) * 0.22) *
                       pipeEnv * hiAmt * pipeSel * (0.52 + 0.52 * snapAmt);
      double malT = max(0, it - 0.00035);
      double malGate = it >= 0.00035;
      double malEnv = exp(-malT / (0.0035 + 0.0025 * snapAmt)) * malGate;
      double mallet = (sin(2 * pi * 4100 * malT + 0.17) * 0.34 +
                       sin(2 * pi * 5800 * malT + 1.16) * 0.48 +
                       sin(2 * pi * 8100 * malT + 2.24) * 0.34) *
                      malEnv * percAmt * (0.58 + 0.68 * snapAmt);
      double lPan = brassSec * 0.68 + stringSec * 0.86 + stringAttack * 0.92 +
                    highSec * 1.10 + reedSec * 0.78 + pipeSec * 0.82 +
                    mallet * 0.76 + flashTone * 0.74 + lowSec * 0.16;
      double rPan = brassSec * 0.66 + stringSec * 0.88 + stringAttack * 0.90 +
                    highSec * 1.08 + reedSec * 0.76 + pipeSec * 0.80 +
                    mallet * 0.74 + flashTone * 0.72 + lowSec * 0.16;
      double hitL =
          lPan + stringSec * widthAmt * 0.070 + highSec * widthAmt * 0.045;
      double hitR =
          rPan - stringSec * widthAmt * 0.070 - highSec * widthAmt * 0.045;
      double baseHitL = hitL;
      double baseHitR = hitR;
      double stkA_L = clamp(sr * (0.00058 + 0.00012 * stackAmt), 2, 4088);
      double stkA_R = clamp(sr * (0.00066 + 0.00014 * stackAmt), 2, 4088);
      double stkB_L = clamp(sr * (0.00135 + 0.00024 * stackAmt), 2, 4088);
      double stkB_R = clamp(sr * (0.00148 + 0.00028 * stackAmt), 2, 4088);
      double stkC_L = clamp(sr * (0.00265 + 0.00042 * stackAmt), 2, 4088);
      double stkC_R = clamp(sr * (0.00288 + 0.00048 * stackAmt), 2, 4088);
      double stkAL = hitImpRoomL.read(stkA_L);
      double stkAR = hitImpRoomR.read(stkA_R);
      double stkBL = hitImpRoomL.read(stkB_L);
      double stkBR = hitImpRoomR.read(stkB_R);
      double stkCL = hitImpRoomL.read(stkC_L);
      double stkCR = hitImpRoomR.read(stkC_R);
      double atkStackL = ((baseHitL - stkAL) * 0.72 + (stkAL - stkBL) * 0.44) *
                         (0.70 + 0.42 * snapAmt);
      double atkStackR = ((baseHitR - stkAR) * 0.72 + (stkAR - stkBR) * 0.44) *
                         (0.70 + 0.42 * snapAmt);
      double hiStackEnv = exp(-it / (0.010 + 0.008 * decayAmt));
      double hiStack = (stringAttack * 0.56 + highSec * 0.42 + reedSec * 0.28 +
                        pipeSec * 0.30 + mallet * 0.24 + flashTone * 0.22) *
                       hiStackEnv;
      double bodyStackEnv =
          (1 - exp(-it / 0.0014)) * exp(-it / (0.026 + 0.022 * bodyAmt));
      double bodyStackL = stkCL * bodyStackEnv * (0.24 + 0.18 * bodyAmt);
      double bodyStackR = stkCR * bodyStackEnv * (0.24 + 0.18 * bodyAmt);
      double stackL = (atkStackL * 0.62 + hiStack * (0.46 + 0.24 * widthAmt) +
                       bodyStackL * 0.72) *
                      stackAmt;
      double stackR = (atkStackR * 0.62 + hiStack * (0.46 - 0.12 * widthAmt) +
                       bodyStackR * 0.72) *
                      stackAmt;
      double rdA = clamp(sr * (0.0042 + 0.0018 * roomAmt), 2, 4088);
      double rdB = clamp(sr * (0.0104 + 0.0038 * roomAmt), 2, 4088);
      double rdC = clamp(sr * (0.0200 + 0.0070 * roomAmt), 2, 4088);
      double erLA = hitImpRoomL.read(rdA);
      double erRA = hitImpRoomR.read(rdA * 1.07);
      double erLB = hitImpRoomL.read(rdB);
      double erRB = hitImpRoomR.read(rdB * 0.94);
      double erLC = hitImpRoomL.read(rdC);
      double erRC = hitImpRoomR.read(rdC * 1.03);
      hitImpRoomL.write(baseHitL);
      hitImpRoomR.write(baseHitR);
      double earlyL = (erRA * 0.34 + erLB * 0.18 + erRC * 0.11) * roomAmt;
      double earlyR = (erLA * 0.34 + erRB * 0.18 + erLC * 0.11) * roomAmt;
      hitL = baseHitL + stackL * 0.58 + earlyL;
      hitR = baseHitR + stackR * 0.58 + earlyR;
      double bodyDrive = clamp(
          drv0 * 0.20 + biteAmt * 0.08 + bodyAmt * 0.06 + massAmt * 0.04, 0, 1);
      double satL = tanh(hitL * (1 + bodyDrive * 2.4));
      double satR = tanh(hitR * (1 + bodyDrive * 2.4));
      impL = mix(hitL, satL, 0.16 * bodyDrive);
      impR = mix(hitR, satR, 0.16 * bodyDrive);
      double im = clamp(p.impact_mix, 0, 100) * 0.01;
      impL = impL * im;
      impR = impR * im;
      it = it + 1 / sr;
      impShotT = it;
    } else {
      hitLo1a = 0;
      hitLo1b = 0;
      hitLo2a = 0;
      hitLo2b = 0;
      hitLo3a = 0;
      hitLo3b = 0;
      hitBr1a = 0;
      hitBr1b = 0;
      hitBr2a = 0;
      hitBr2b = 0;
      hitBr3a = 0;
      hitBr3b = 0;
      hitBr4a = 0;
      hitBr4b = 0;
      hitSt1a = 0;
      hitSt1b = 0;
      hitSt2a = 0;
      hitSt2b = 0;
      hitSt3a = 0;
      hitSt3b = 0;
      hitSt4a = 0;
      hitSt4b = 0;
      hitHi1a = 0;
      hitHi1b = 0;
      hitHi2a = 0;
      hitHi2b = 0;
      hitHi3a = 0;
      hitHi3b = 0;
      hitImpEnv = 0;
      hitCrackEnv = 0;
      hitBiteEnv = 0;
      impL = 0;
      impR = 0;
      impShotT = 99;
    }
  }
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
    double psym = clamp(p.pno_symp, 0, 100) * 0.01;
    double pchor = clamp(p.pno_detune, 0, 100) * 0.01;
    double ptine = clamp(p.pno_tine, 0, 100) * 0.01;
    double acoustic = 1 - clamp(ptine * 1.15, 0, 0.90);
    double decscale =
        (1.50 - 0.72 * keypos) * (0.34 + 2.35 * pdec) * (1 + 0.46 * psym);
    double pbase = (470 + max(p.fm_decay, 250) * 0.40) * decscale;
    e1 = e1 * exp(-1 / (max(0.20, pbase * 3.75 * 0.001) * sr));
    e2 = e2 * exp(-1 / (max(0.14, pbase * 2.20 * 0.001) * sr));
    e3 = e3 * exp(-1 / (max(0.10, pbase * 1.26 * 0.001) * sr));
    e4 = e4 * exp(-1 / (max(0.065, pbase * 0.70 * 0.001) * sr));
    e5 = e5 * exp(-1 / (max(0.040, pbase * 0.38 * 0.001) * sr));
    if (g == 0) {
      e1 = e1 * exp(-1 / (0.88 * sr));
      e2 = e2 * exp(-1 / (0.68 * sr));
      e3 = e3 * exp(-1 / (0.50 * sr));
      e4 = e4 * exp(-1 / (0.34 * sr));
      e5 = e5 * exp(-1 / (0.22 * sr));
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
    pnochph = wrap(pchp + (0.19 + 0.18 * pchor) / sr, 0, 1);
    double pchmod = sin(2 * pi * pchp);
    double detcents = 0.28 + pchor * 10.8 + pchmod * pchor * 1.75;
    double dmul2 = pow(2, detcents / 1200);
    double dmul3 = pow(2, (-detcents * 0.82 - pchmod * pchor * 0.72) / 1200);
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
    double pm1 = sin(2 * pi * pph1) * e1;
    double pm2 = sin(2 * pi * wrap(pph1 * (2.000 + stretch), 0, 1)) * e2 *
                 (0.22 + 0.34 * pcolor);
    double pm3 = sin(2 * pi * wrap(pph1 * (3.003 + stretch * 2.0), 0, 1)) * e3 *
                 (0.085 + 0.29 * pcolor);
    double pm4 = sin(2 * pi * wrap(pph1 * (4.011 + stretch * 4.2), 0, 1)) * e4 *
                 (0.026 + 0.21 * pcolor);
    double pm5 = sin(2 * pi * wrap(pph1 * (5.031 + stretch * 7.0), 0, 1)) * e5 *
                 (0.009 + 0.145 * pcolor);
    double pm6 = sin(2 * pi * wrap(pph1 * (6.064 + stretch * 10.2), 0, 1)) *
                 e5 * (0.004 + 0.092 * pcolor);
    double pm7 = sin(2 * pi * wrap(pph1 * (7.112 + stretch * 14.0), 0, 1)) *
                 e5 * (0.002 + 0.055 * pcolor);
    double pm8 = sin(2 * pi * wrap(pph1 * (8.174 + stretch * 18.0), 0, 1)) *
                 e5 * (0.001 + 0.032 * pcolor);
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
    double tinewave = (sin(2 * pi * wrap(pph1 * 2.01, 0, 1)) * e3 * 0.52 +
                       sin(2 * pi * wrap(pph1 * 4.03, 0, 1)) * e4 * 0.32 +
                       sin(2 * pi * wrap(pph1 * 7.11, 0, 1)) * e5 * 0.18) *
                      ptine;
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
    double felt = sin(2 * pi * wrap(pph1 * (5.4 + 4.4 * pbright), 0, 1));
    double phit =
        (hatkhi * (0.30 + 0.70 * phn) + felt * (0.30 + 0.36 * (1 - phn))) *
        phm * clamp(p.hammer, 0, 100) * 0.0095 * (0.34 + 0.86 * vm) *
        (0.50 + 0.68 * pbright);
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
    woodL = pmidL - plowL;
    woodR = pmidR - plowR;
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
    sbdL = (plowL * (0.18 + 0.30 * pbodyamt) + woodL * (0.20 + 0.40 * psbd) +
            pbl * (0.08 + 0.28 * psbd)) *
           acoustic;
    sbdR = (plowR * (0.18 + 0.30 * pbodyamt) + woodR * (0.20 + 0.40 * psbd) +
            pbrg * (0.08 + 0.28 * psbd)) *
           acoustic;
    double bloomL = (syL * 0.055 + sy2L * 0.17 + sy2R * 0.07) * psym *
                    (0.58 + 0.42 * acoustic);
    double bloomR = (syR * 0.055 + sy2R * 0.17 + sy2L * 0.07) * psym *
                    (0.58 + 0.42 * acoustic);
    double pmix = clamp(p.piano_mix, 0, 100) * 0.01;
    pnoL = (praw * (0.54 + 0.20 * pbright) + sbdL + bloomL + phit * 0.10) *
           pmix * 0.96 * (0.60 + 0.44 * vm);
    pnoR = (pright * (0.53 + 0.20 * pbright) + sbdR + bloomR + phit * 0.08) *
           pmix * 0.96 * (0.60 + 0.44 * vm);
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
      phard = clamp((0.32 + 0.50 * vm + 0.18 * pbright) *
                        (0.58 + 0.42 * hammerbright),
                    0, 1);
      double pextime = 0.0011 + 0.0052 * (1 - phard);
      pex = pex * exp(-1 / (pextime * sr));
      pnoexc = pex;
      pnoise = ncol * (0.28 + 0.32 * pbright);
      double pfelt = (sin(2 * pi * wrap(pph1 * 1.49, 0, 1)) * 0.48 +
                      sin(2 * pi * wrap(pph1 * 2.37, 0, 1)) * 0.31 +
                      sin(2 * pi * wrap(pph1 * 3.71, 0, 1)) * 0.16);
      double pstrike = (pnoise * 0.48 + pfelt * (0.42 + 0.18 * (1 - phn))) *
                       pex * (0.42 + 0.98 * vm);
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
      double pdetc = 0.24 + pchor * 10.2 + pchmod * pchor * 1.35;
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
      double presL = tanh((prL * 0.62 + rboardL * 0.92) * 1.08) * pmix *
                     (0.54 + 0.48 * vm);
      double presR = tanh((prR * 0.62 + rboardR * 0.92) * 1.08) * pmix *
                     (0.54 + 0.48 * vm);
      double pblend = clamp(pac * (0.88 + 0.10 * psbd), 0, 0.97);
      pnoL = mix(pnoL, presL, pblend);
      pnoR = mix(pnoR, presR, pblend);
    }
    double pphys = clamp(p.pno_phys_mix, 0, 100) * 0.01 * acoustic;
    if (pphys > 0.001) {
      double pwstiff = clamp(p.pno_stiffness, 0, 100) * 0.01;
      double pwdamp = clamp(p.pno_damper, 0, 100) * 0.01;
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
          clamp(0.085 + pbright * 0.30 + hammerbright * 0.18 - pwdamp * 0.075,
                0.055, 0.54);
      double pwd1 = pnoWgD1 + (pwraw1 - pnoWgD1) * pwCoef;
      pnoWgD1 = pwd1;
      double pwd2 = pnoWgD2 + (pwraw2 - pnoWgD2) * pwCoef;
      pnoWgD2 = pwd2;
      double pwd3 = pnoWgD3 + (pwraw3 - pnoWgD3) * pwCoef;
      pnoWgD3 = pwd3;
      double pwDecaySec =
          (1.30 + 8.2 * pdec) * (1.20 - 0.46 * keypos) * (1 - 0.16 * pwdamp) +
          psym * 1.20;
      double pwReleaseSec = 0.075 + (1 - pwdamp) * 1.65 + psym * 0.42;
      double pwfb1 = exp(-pwper1 / (max(0.16, pwDecaySec) * sr));
      double pwfb2 = exp(-pwper2 / (max(0.15, pwDecaySec * 0.92) * sr));
      double pwfb3 = exp(-pwper3 / (max(0.14, pwDecaySec * 0.88) * sr));
      if (g == 0) {
        pwfb1 = exp(-pwper1 / (max(0.045, pwReleaseSec) * sr));
        pwfb2 = exp(-pwper2 / (max(0.043, pwReleaseSec * 0.92) * sr));
        pwfb3 = exp(-pwper3 / (max(0.040, pwReleaseSec * 0.86) * sr));
      }
      double pwNoise = ncol * (0.18 + 0.50 * hammerbright) * (0.58 + 0.64 * vm);
      double pwFelt = sin(2 * pi * wrap(pph1 * (1.52 + 2.4 * pbright), 0, 1)) *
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
      double pwPhysL =
          tanh((pwStrL * 0.72 + pwbL * (0.38 + 0.42 * psbd) + pwDupL * 0.16) *
               1.02) *
          pmix * (0.54 + 0.46 * vm);
      double pwPhysR =
          tanh((pwStrR * 0.72 + pwbR * (0.38 + 0.42 * psbd) + pwDupR * 0.16) *
               1.02) *
          pmix * (0.54 + 0.46 * vm);
      double pwBlend = clamp(pphys * (0.52 + 0.34 * psbd), 0, 0.86);
      pnoL = mix(pnoL, pwPhysL, pwBlend);
      pnoR = mix(pnoR, pwPhysR, pwBlend);
    }
    double pairctl = clamp((p.toneeq_air - 50) * 0.020, 0, 1);
    double ppresctl = clamp((p.toneeq_pres - 50) * 0.018, 0, 1);
    double pshine = clamp((pbright - 0.08) * 2.05 + ppresctl * 0.58 +
                              pairctl * 0.66 + vm * 0.12,
                          0, 1.85) *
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
    double pglue = clamp(0.018 + 0.050 * pshine, 0, 0.10);
    double pglL = tanh(pnoL * (1.10 + 0.34 * pshine)) * 0.96;
    double pglR = tanh(pnoR * (1.10 + 0.34 * pshine)) * 0.96;
    pnoL = mix(pnoL, pglL, pglue);
    pnoR = mix(pnoR, pglR, pglue);
  }
  double gtrL = 0;
  double gtrR = 0;
  double gtrRangeLo = clamp(p.str_low_note, 0, 127);
  double gtrRangeHi = max(gtrRangeLo, clamp(p.str_high_note, 0, 127));
  double gtrRangeGate =
      (note.knote >= gtrRangeLo) && (note.knote <= gtrRangeHi);
  if ((p.gtr_mix > 0.001) && gtrRangeGate) {
    double ge = gtrenv;
    double gpe = gtrpickenv;
    double artLegatoTrig = artMove && (artStyle > 0.5);
    double artGtrTrig = envtrig || artLegatoTrig;
    double tapAmt = clamp(p.gtr_tap_attack, 0, 100) * 0.01;
    double deadAmt = clamp(p.gtr_dead_note, 0, 100) * 0.01;
    double squeakAmt = clamp(p.gtr_fret_squeak, 0, 100) * 0.01;
    double brushAmt = clamp(p.gtr_brush_amt, 0, 100) * 0.01;
    double rakeAmt = clamp(p.gtr_rake_amt, 0, 100) * 0.01;
    double scrapeAmt = clamp(p.gtr_scrape_amt, 0, 100) * 0.01;
    if (artGtrTrig) {
      double velDyn = 0.58 + 0.42 * vm;
      if (artTap > 0.5) {
        ge = 0.82 + 0.18 * vm;
        gpe = (0.12 + 0.88 * tapAmt) * velDyn;
      } else if (artHammer > 0.5) {
        double hammerDir = 0.24 + 0.76 * artUp;
        ge = max(ge, (0.54 + 0.20 * artUp) * velDyn * hammerDir);
        gpe = (0.068 + 0.122 * artUp) * velDyn * hammerDir;
      } else if (artPull > 0.5) {
        double pullDir = 0.26 + 0.74 * artDown;
        ge = max(ge, (0.43 + 0.18 * artDown) * velDyn * pullDir);
        gpe = (0.044 + 0.082 * artDown) * velDyn * pullDir;
      } else if (artSlide > 0.5) {
        ge = max(ge, 0.86 * velDyn);
        gpe = 0.022 * velDyn;
      } else if (artBrush > 0.5) {
        ge = 0.42 * velDyn;
        gpe = 0.88 * velDyn;
      } else if (artRake > 0.5) {
        ge = 0.70 * velDyn;
        gpe = 0.68 * velDyn;
      } else if (artScrape > 0.5) {
        ge = 0.19 * velDyn;
        gpe = 0.32 * velDyn;
      } else if (artBend > 0.5 || artPreBend > 0.5 || artRelease > 0.5) {
        ge = 0.96;
        gpe = 0.88 * velDyn;
      } else if (artTremPick > 0.5) {
        ge = 0.96;
        gpe = 0.92 * velDyn;
      } else if (artTrill > 0.5) {
        ge = 0.92;
        gpe = 0.70 * velDyn;
      } else if (artWhammy > 0.5) {
        ge = 0.96;
        gpe = 0.88 * velDyn;
      } else if (artSwell > 0.5) {
        ge = 0.96;
        gpe = 0.028 * velDyn;
      } else if (artTapHarm > 0.5) {
        ge = 0.92;
        gpe = (0.08 + 0.92 * tapAmt) * velDyn;
      } else {
        ge = 1;
        gpe = 1;
      }
    }
    double palm = clamp(p.palm_mute, 0, 100) * 0.01;
    double body = clamp(p.gtr_body, 0, 100) * 0.01;
    double mat = clamp(p.gtr_material, 0, 100) * 0.01;
    double hmode = clamp(p.gtr_harmonic_mode, 0, 4);
    double hm12 = clamp(1 - abs(hmode - 1), 0, 1);
    double hm7 = clamp(1 - abs(hmode - 2), 0, 1);
    double hm5 = clamp(1 - abs(hmode - 3), 0, 1);
    double hpin = clamp(1 - abs(hmode - 4), 0, 1);
    double hnat = clamp(hm12 + hm7 + hm5, 0, 1);
    double hactive = clamp(hnat + hpin, 0, 1);
    double bsize0 = clamp(p.gtr_body_size, 0, 100) * 0.01;
    double bair0 = clamp(p.gtr_body_air, 0, 100) * 0.01;
    double btype = clamp(p.gtr_body_type, 0, 4);
    double bt0 = clamp(1 - abs(btype - 0), 0, 1);
    double bt1 = clamp(1 - abs(btype - 1), 0, 1);
    double bt2 = clamp(1 - abs(btype - 2), 0, 1);
    double bt3 = clamp(1 - abs(btype - 3), 0, 1);
    double bt4 = clamp(1 - abs(btype - 4), 0, 1);
    double bsizeType =
        0.42 * bt0 + 0.30 * bt1 + 0.45 * bt2 + 0.68 * bt3 + 0.82 * bt4;
    double bairType =
        0.32 * bt0 + 0.22 * bt1 + 0.18 * bt2 + 0.30 * bt3 + 0.38 * bt4;
    double bodyColor =
        0.90 * bt0 + 0.96 * bt1 + 1.00 * bt2 + 0.94 * bt3 + 0.88 * bt4;
    double bsize = clamp(bsize0 + (bsizeType - 0.45) * 0.42, 0, 1);
    double bair = clamp(bair0 + (bairType - 0.18) * 0.38, 0, 1);
    double pup = clamp(p.gtr_pickup, 0, 100) * 0.01;
    double matring = 0.78 + 0.32 * mat;
    double gd = clamp(p.gtr_string_decay, 0, 100) * 0.01;
    double gs = clamp(p.gtr_string_sustain, 0, 100) * 0.01;
    double gr = clamp(p.gtr_string_release, 0, 100) * 0.01;
    double decaySec = 0.18 + pow(gd, 1.8) * 5.20;
    decaySec = decaySec * matring * (1 - 0.86 * palm) *
               (1 + 0.32 * hnat + 0.10 * hpin) * (1 - 0.92 * deadAmt) *
               (1 - 0.78 * artBrush * brushAmt) *
               (1 - 0.32 * artRake * rakeAmt) *
               (1 - 0.70 * artScrape * scrapeAmt);
    decaySec = max(0.055, decaySec);
    double sustainThreshold = 0.025 + gs * 0.48;
    double tailMult = 1 + gs * 7.5;
    if (g > 0) {
      double currentDecay =
          ge > sustainThreshold ? decaySec : decaySec * tailMult;
      ge = ge * exp(-1 / (max(0.045, currentDecay) * sr));
    } else {
      double releaseSec = 0.025 + pow(gr, 1.6) * 2.40;

      double pedalTailSec = 0.38 + srt * (0.72 + gd * 1.10 + gs * 1.85);
      releaseSec = max(releaseSec, pedalTailSec);
      ge = ge * exp(-1 / (max(0.020, releaseSec) * sr));
    }
    pk = clamp(p.gtr_pick, 0, 100) * 0.01;
    double ast = clamp(p.gtr_attack_style, 0, 5);
    double as0 = clamp(1 - abs(ast - 0), 0, 1);
    double as1 = clamp(1 - abs(ast - 1), 0, 1);
    double as2 = clamp(1 - abs(ast - 2), 0, 1);
    double as3 = clamp(1 - abs(ast - 3), 0, 1);
    double as4 = clamp(1 - abs(ast - 4), 0, 1);
    double as5 = clamp(1 - abs(ast - 5), 0, 1);
    double astHard = 0.52 * as0 + 0.68 * as1 + 0.82 * as2 + 0.78 * as3 +
                     1.00 * as4 + 1.16 * as5;
    double astNoise = 0.32 * as0 + 0.44 * as1 + 0.68 * as2 + 0.72 * as3 +
                      1.00 * as4 + 1.26 * as5;
    double astBright = 0.84 * as0 + 0.92 * as1 + 1.06 * as2 + 0.96 * as3 +
                       1.00 * as4 + 1.12 * as5;
    double astDecay = 1.24 * as0 + 1.12 * as1 + 0.98 * as2 + 1.04 * as3 +
                      1.00 * as4 + 0.88 * as5;
    gpe = gpe * exp(-1 / ((0.0038 + 0.026 * (1 - pk)) * astDecay * sr));
    gtrenv = ge;
    gtrpickenv = gpe;
    double gpL = gtrphL;
    double gpR = gtrphR;
    double hdiv = max(1, 1 + hm12 + 2 * hm7 + 3 * hm5);
    double hbf = bf / hdiv;
    double gdt = clamp(hbf / sr, 0.0000001, 0.45);
    double gdtR =
        clamp((hbf * (1.00045 + 0.00050 * mat)) / sr, 0.0000001, 0.45);
    gtrphL = wrap(gpL + gdt, 0, 1);
    gtrphR = wrap(gpR + gdtR, 0, 1);
    double brt =
        clamp(clamp(p.gtr_bright, 0, 100) * 0.01 * astBright *
                  (1 - 0.16 * artHammer - 0.08 * artPull + 0.26 * artTap -
                   0.22 * artBrush + 0.10 * artRake - 0.35 * artScrape),
              0, 1);
    double pickpos = clamp(p.gtr_pick_position, 0, 100) * 0.01;
    ppos = clamp(0.10 + 0.72 * pk + (pickpos - 0.5) * 0.46, 0.04, 0.94);
    double h1 = abs(sin(pi * ppos)) * (1.10 - 0.10 * mat);
    double h2 = abs(sin(2 * pi * ppos)) * (0.24 + 0.46 * brt + 0.10 * mat);
    double h3 = abs(sin(3 * pi * ppos)) * (0.12 + 0.36 * brt + 0.12 * mat);
    double h4 = abs(sin(4 * pi * ppos)) * (0.055 + 0.25 * brt + 0.12 * mat);
    double h5 = abs(sin(5 * pi * ppos)) * (0.025 + 0.18 * brt + 0.11 * mat);
    double h6 =
        abs(sin(6 * pi * ppos)) * (0.010 + 0.115 * brt) * (0.28 + 0.72 * mat);
    double h7 =
        abs(sin(7 * pi * ppos)) * (0.008 + 0.125 * brt) * (0.24 + 0.76 * mat);
    double h8 =
        abs(sin(8 * pi * ppos)) * (0.005 + 0.085 * brt) * (0.20 + 0.80 * mat);
    double tapHarmAmt = artTapHarm * tapAmt;
    double pinNode = 0.52 + 0.48 * abs(sin(6 * pi * ppos));
    h1 = h1 * max(0.002, 1 - 0.998 * hnat - 0.92 * hpin) *
         (1 - 0.92 * tapHarmAmt);
    h2 = h2 * max(0.035, 1 - 0.92 * hm7 - 0.92 * hm5) *
         (1 + 8.4 * hm12 + 0.35 * hpin + 7.8 * tapHarmAmt);
    h3 = h3 * max(0.035, 1 - 0.90 * hm12 - 0.90 * hm5) *
         (1 + 8.2 * hm7 + 2.2 * hpin * (0.65 + 0.35 * pinNode));
    h4 = h4 * max(0.035, 1 - 0.85 * hm7) *
         (1 + 2.7 * hm12 + 9.2 * hm5 + 1.7 * hpin * (1.12 - 0.24 * pinNode));
    h5 = h5 * max(0.07, 1 - 0.84 * hnat) * (1 + 3.4 * hpin * pinNode);
    h6 = h6 * (1 + 2.0 * hm12 + 2.9 * hm7 + 0.85 * hm5 + 1.8 * hpin * pinNode);
    h7 = h7 * (1 + 0.12 * hm7 + 1.3 * hpin);
    h8 = h8 * (1 + 0.9 * hm12 + 2.6 * hm5 + 1.1 * hpin);
    double hdec = 0.20 + 0.80 * ge;
    double s1L = sin(2 * pi * gpL);
    s2L = sin(2 * pi * wrap(gpL * (2.0000 + 0.00018 * mat), 0, 1));
    s3L = sin(2 * pi * wrap(gpL * (3.0000 + 0.00045 * mat), 0, 1));
    double s4L = sin(2 * pi * wrap(gpL * (4.0000 + 0.00082 * mat), 0, 1));
    double s5L = sin(2 * pi * wrap(gpL * (5.0000 + 0.00130 * mat), 0, 1));
    double s6L = sin(2 * pi * wrap(gpL * (6.0000 + 0.00185 * mat), 0, 1));
    double s7L = sin(2 * pi * wrap(gpL * (7.0000 + 0.00245 * mat), 0, 1));
    double s8L = sin(2 * pi * wrap(gpL * (8.0000 + 0.00310 * mat), 0, 1));
    double s1R = sin(2 * pi * gpR);
    s2R = sin(2 * pi * wrap(gpR * (2.0000 + 0.00019 * mat), 0, 1));
    s3R = sin(2 * pi * wrap(gpR * (3.0000 + 0.00047 * mat), 0, 1));
    double s4R = sin(2 * pi * wrap(gpR * (4.0000 + 0.00085 * mat), 0, 1));
    double s5R = sin(2 * pi * wrap(gpR * (5.0000 + 0.00134 * mat), 0, 1));
    double s6R = sin(2 * pi * wrap(gpR * (6.0000 + 0.00190 * mat), 0, 1));
    double s7R = sin(2 * pi * wrap(gpR * (7.0000 + 0.00252 * mat), 0, 1));
    double s8R = sin(2 * pi * wrap(gpR * (8.0000 + 0.00318 * mat), 0, 1));
    double gwL = s1L * h1 + s2L * h2 + s3L * h3 * hdec + s4L * h4 * hdec +
                 s5L * h5 * hdec + s6L * h6 * hdec * hdec +
                 s7L * h7 * hdec * hdec + s8L * h8 * hdec * hdec;
    double gwR = s1R * h1 + s2R * h2 * 0.94 + s3R * h3 * 1.05 * hdec +
                 s4R * h4 * 0.89 * hdec + s5R * h5 * 1.07 * hdec +
                 s6R * h6 * 0.93 * hdec * hdec + s7R * h7 * 0.86 * hdec * hdec +
                 s8R * h8 * 1.04 * hdec * hdec;
    double gnorm = max(0.72, h1 + h2 + h3 + h4 + h5 + h6 + h7 + h8);
    double harmModeGain = 1 + 0.12 * hnat + 0.10 * hpin + 0.085 * tapHarmAmt;
    gwL = gwL / gnorm * harmModeGain;
    gwR = gwR / gnorm * harmModeGain;
    double gpnoise =
        clamp(clamp(p.gtr_picknoise, 0, 100) * 0.01 * astNoise, 0, 1) *
        (1 - 0.88 * hnat - 0.45 * hpin) *
        (1 - 0.76 * artTap - 0.90 * artHammer - 0.94 * artPull -
         0.96 * artSlide - 0.88 * artTapHarm);
    double pkn = (ncol * (0.80 - 0.16 * mat) +
                  sin(2 * pi * wrap(gpL * 9.3, 0, 1)) * (0.20 + 0.16 * mat)) *
                 gpe * (0.0003 + 0.026 * pk * gpnoise) * (0.52 + 0.74 * vm) *
                 (0.70 + 0.55 * mat);
    double fbamtg = clamp(p.gtr_feedback, 0, 100) * 0.01;
    double fbsig =
        sin(2 * pi * wrap(gpL * 2.003, 0, 1)) * fbamtg * (0.07 + 0.42 * ge);
    double gth =
        clamp(p.gtr_thump, 0, 100) * 0.01 * (1 - 0.96 * hnat - 0.72 * hpin);
    double thumpL = sin(2 * pi * gpL) * ge * gth * 0.38;
    double thumpR = sin(2 * pi * gpR) * ge * gth * 0.35;
    double phys = clamp(p.gtr_physical_mix, 0, 100) * 0.01 *
                  (1 - 0.995 * hnat - 0.78 * hpin);
    phard = clamp(clamp(p.gtr_pick_hardness, 0, 100) * 0.01 * astHard, 0, 1);
    sdamp = clamp(p.gtr_string_damping, 0, 100) * 0.01;
    double wgPeriodL = clamp(sr / max(bf, 25), 2, 8190);
    double wgPeriodR =
        clamp(sr / max(bf * (1.00035 + 0.00040 * mat), 25), 2, 8190);
    double wgRawL = gtrWGL.read(wgPeriodL);
    double wgRawR = gtrWGR.read(wgPeriodR);
    double wgCoef = clamp(0.06 + (1 - sdamp) * 0.34 + phard * 0.12, 0.04, 0.54);
    double wgFiltL = gtrWGDampL + (wgRawL - gtrWGDampL) * wgCoef;
    double wgFiltR = gtrWGDampR + (wgRawR - gtrWGDampR) * wgCoef;
    gtrWGDampL = wgFiltL;
    gtrWGDampR = wgFiltR;
    double wgFb = clamp(0.930 + gd * 0.057 + gs * 0.010, 0.920, 0.9975);
    double wgExcL = (ncol * (0.24 + 0.12 * phard) +
                     sin(2 * pi * gpL) * (0.38 - 0.10 * phard)) *
                    gpe * (0.18 + 0.82 * phard) * (0.55 + 0.55 * vm);
    double wgExcR = (ncol * (0.21 + 0.10 * phard) +
                     sin(2 * pi * gpR) * (0.34 - 0.08 * phard)) *
                    gpe * (0.18 + 0.82 * phard) * (0.55 + 0.55 * vm);
    gtrWGL.write(wgExcL + wgFiltL * wgFb);
    gtrWGR.write(wgExcR + wgFiltR * wgFb);
    double wgGate = clamp(ge * 3.5, 0, 1);
    double wgSigL = wgRawL * wgGate * 0.88;
    double wgSigR = wgRawR * wgGate * 0.88;
    double synthStringL = gwL * ge;
    double synthStringR = gwR * ge;
    double stringL = mix(synthStringL, wgSigL, phys);
    double stringR = mix(synthStringR, wgSigR, phys);

    double tapToneL = (s3L * 0.18 + s4L * 0.48 + s7L * 0.22 + s8L * 0.12) *
                      gpe * artTap * tapAmt * (0.38 + 0.22 * vm);
    double tapToneR = (s3R * 0.17 + s4R * 0.46 + s7R * 0.24 + s8R * 0.13) *
                      gpe * artTap * tapAmt * (0.35 + 0.20 * vm);

    double sqenv = gtrSqueakEnv;
    if (artMove && (squeakAmt > 0.001 || artSlide > 0.5))
      sqenv = 1;
    sqenv = sqenv * exp(-1 / (0.052 * sr));
    gtrSqueakEnv = sqenv;
    double sqLoC = 1 - exp(-2 * pi * 1800 / sr);
    double sqHiC = 1 - exp(-2 * pi * min(6200, sr * 0.34) / sr);
    double sqLoL = gtrSqLoL + (ncol - gtrSqLoL) * sqLoC;
    gtrSqLoL = sqLoL;
    double sqLoR = gtrSqLoR + (ncol - gtrSqLoR) * sqLoC;
    gtrSqLoR = sqLoR;
    double sqHiL = gtrSqHiL + (ncol - gtrSqHiL) * sqHiC;
    gtrSqHiL = sqHiL;
    double sqHiR = gtrSqHiR + (ncol - gtrSqHiR) * sqHiC;
    gtrSqHiR = sqHiR;
    double sqBandL = sqHiL - sqLoL;
    double sqBandR = sqHiR - sqLoR;
    double sqInterval = 0.60 + 0.070 * min(artDelta, 5);
    double sqLevel =
        clamp((squeakAmt + artSlide * 0.20) * sqInterval, 0, 1) * sqenv;
    double squeakL = sqBandL * sqLevel * 0.22;
    double squeakR = sqBandR * sqLevel * 0.195;

    double deadNoiseL =
        (ncol * 0.55 + s3L * 0.18 + s5L * 0.10) * gpe * deadAmt * 0.22;
    double deadNoiseR =
        (ncol * 0.50 + s3R * 0.17 + s5R * 0.11) * gpe * deadAmt * 0.21;

    double benv = gtrBrushEnv;
    if (artGtrTrig && artBrush > 0.5)
      benv = 1;
    benv = benv * exp(-1 / (0.030 * sr));
    gtrBrushEnv = benv;
    double bLoC = 1 - exp(-2 * pi * 700 / sr);
    double bHiC = 1 - exp(-2 * pi * min(4800, sr * 0.34) / sr);
    double bLoL = gtrBrushLpL + (ncol - gtrBrushLpL) * bLoC;
    gtrBrushLpL = bLoL;
    double bLoR = gtrBrushLpR + (ncol - gtrBrushLpR) * bLoC;
    gtrBrushLpR = bLoR;
    double bHiL = gtrBrushHiL + (ncol - gtrBrushHiL) * bHiC;
    gtrBrushHiL = bHiL;
    double bHiR = gtrBrushHiR + (ncol - gtrBrushHiR) * bHiC;
    gtrBrushHiR = bHiR;
    double brushVel = 0.55 + 0.45 * vm;
    double brushL = ((bHiL - bLoL) * 0.43 + (s4L + s5L) * 0.034) * benv *
                    brushAmt * artBrush * brushVel;
    double brushR = ((bHiR - bLoR) * 0.40 + (s4R + s5R) * 0.031) * benv *
                    brushAmt * artBrush * brushVel;

    double renv = gtrRakeEnv;
    double rph = gtrRakePhase;
    if (artGtrTrig && artRake > 0.5) {
      renv = 1;
      rph = 0;
    }
    rph = wrap(rph + (92 + 80 * rakeAmt) / sr, 0, 1);
    renv = renv * exp(-1 / (0.048 * sr));
    gtrRakeEnv = renv;
    gtrRakePhase = rph;
    double rPulse1 = pow(max(0, sin(2 * pi * rph)), 12);
    double rPulse2 =
        pow(max(0, sin(2 * pi * wrap(rph * 1.93 + 0.21, 0, 1))), 14) * 0.62;
    double rPulse3 =
        pow(max(0, sin(2 * pi * wrap(rph * 2.71 + 0.47, 0, 1))), 16) * 0.36;
    double rPulse = clamp(rPulse1 + rPulse2 + rPulse3, 0, 1);
    double rakeC =
        1 - exp(-2 * pi * min(3200 + 3000 * rakeAmt, sr * 0.34) / sr);
    double rakeLpL = gtrRakeLpL + (ncol - gtrRakeLpL) * rakeC;
    gtrRakeLpL = rakeLpL;
    double rakeLpR = gtrRakeLpR + (ncol - gtrRakeLpR) * rakeC;
    gtrRakeLpR = rakeLpR;
    double rakeVel = 0.50 + 0.50 * vm;
    double rakeL = rakeLpL * rPulse * renv * rakeAmt * artRake * 0.31 * rakeVel;
    double rakeR = rakeLpR * rPulse * renv * rakeAmt * artRake * 0.28 * rakeVel;
    double rakeMask = 1 - renv * rakeAmt * artRake * (0.53 + 0.09 * vm);

    double scenv = gtrScrapeEnv;
    if (artGtrTrig && artScrape > 0.5)
      scenv = 1;
    double scrapeSec = 0.14 + 0.54 * scrapeAmt;
    scenv = scenv * exp(-1 / (scrapeSec * sr));
    gtrScrapeEnv = scenv;
    double scrapeReg = clamp((note.knote - 40) / 48, 0, 1);
    double scFc = 780 + 5200 * scenv + 760 * scrapeReg;
    double scLoC = 1 - exp(-2 * pi * max(430, scFc * 0.52) / sr);
    double scHiC = 1 - exp(-2 * pi * min(scFc, sr * 0.34) / sr);
    double scLoL = gtrScrapeLoL + (ncol - gtrScrapeLoL) * scLoC;
    gtrScrapeLoL = scLoL;
    double scLoR = gtrScrapeLoR + (ncol - gtrScrapeLoR) * scLoC;
    gtrScrapeLoR = scLoR;
    double scHiL = gtrScrapeHiL + (ncol - gtrScrapeHiL) * scHiC;
    gtrScrapeHiL = scHiL;
    double scHiR = gtrScrapeHiR + (ncol - gtrScrapeHiR) * scHiC;
    gtrScrapeHiR = scHiR;
    double scGrain =
        0.54 +
        0.46 * abs(sin(2 * pi *
                       wrap(gpL * (25.0 + note.knote * 0.10) + scenv * 14.5, 0,
                            1)));
    double scrapeVel = 0.62 + 0.38 * vm;
    double scrapeL = (scHiL - scLoL) * scenv * scrapeAmt * artScrape * scGrain *
                     0.44 * scrapeVel;
    double scrapeR = (scHiR - scLoR) * scenv * scrapeAmt * artScrape *
                     (0.62 + 0.38 * scGrain) * 0.40 * scrapeVel;
    double scrapeMask = 1 - artScrape * scrapeAmt * 0.84;

    stringL =
        (stringL * (1 - 0.88 * deadAmt) + tapToneL + squeakL + deadNoiseL) *
            rakeMask * scrapeMask +
        brushL + rakeL + scrapeL;
    stringR =
        (stringR * (1 - 0.88 * deadAmt) + tapToneR + squeakR + deadNoiseR) *
            rakeMask * scrapeMask +
        brushR + rakeR + scrapeR;

    tph = gtrTremPickPhase;
    if (envtrig && artTremPick > 0.5)
      tph = 0;
    tph = wrap(tph + clamp(p.gtr_trempick_rate, 4, 30) / sr, 0, 1);
    gtrTremPickPhase = tph;
    double tpPulse = pow(max(0, sin(2 * pi * tph)), 14) * artTremPick;
    double tpVel = 0.60 + 0.40 * vm;
    double tpNoise = ncol * tpPulse * 0.072 * tpVel;
    double tpEdge =
        (s3L * 0.55 + s5L * 0.30 + s7L * 0.15) * tpPulse * 0.070 * tpVel;
    stringL = stringL * (1 + tpPulse * (0.30 + 0.10 * vm)) + tpNoise + tpEdge;
    stringR = stringR * (1 + tpPulse * (0.27 + 0.09 * vm)) + tpNoise * 0.86 +
              tpEdge * 0.78;

    double swE = gtrSwellEnv;
    if (envtrig && artSwell > 0.5)
      swE = 0;
    double swMs = clamp(p.gtr_swell_ms, 0, 3000);
    if (artSwell > 0.5 && g > 0) {
      if (swMs <= 1)
        swE = 1;
      else
        swE = swE + (1 - swE) * (1 - exp(-5 / (swMs * 0.001 * sr)));
    } else if (artSwell < 0.5)
      swE = 1;
    gtrSwellEnv = swE;
    double swellGain = mix(1, swE, artSwell);
    stringL = stringL * swellGain;
    stringR = stringR * swellGain;

    double thVel = 0.58 + 0.42 * vm;
    double thToneL = (s2L * 0.52 + s4L * 0.30 + s6L * 0.12 + s8L * 0.06) * gpe *
                     tapHarmAmt * 0.355 * thVel;
    double thToneR = (s2R * 0.50 + s4R * 0.31 + s6R * 0.13 + s8R * 0.06) * gpe *
                     tapHarmAmt * 0.325 * thVel;
    stringL = stringL + thToneL;
    stringR = stringR + thToneR;
    double slapmix = clamp(p.gtr_slap_mix, 0, 100) * 0.01;
    double thamt = clamp(p.gtr_slap_thumb, 0, 100) * 0.01;
    double clamt = clamp(p.gtr_slap_clack, 0, 100) * 0.01;
    double popamt = clamp(p.gtr_slap_pop, 0, 100) * 0.01;
    double sltone = clamp(p.gtr_slap_tone, 0, 100) * 0.01;
    double sldec = clamp(p.gtr_slap_decay, 0, 100) * 0.01;
    double senv = gtrSlapEnv;
    if (envtrig)
      senv = 1;
    double slapDecaySec = 0.010 + pow(sldec, 1.35) * 0.115;
    senv = senv * exp(-1 / (slapDecaySec * sr));
    gtrSlapEnv = senv;
    double thumbEnv = pow(senv, 1.12);
    double bounceEnv = pow(senv, 0.62);
    double clackEnv = pow(senv, 3.40);
    double popEnv = pow(senv, 2.55);
    double slapNoiseL = ncol;
    double slapNoiseR =
        ncol * 0.84 + sin(2 * pi * wrap(gpR * 13.37, 0, 1)) * 0.16;
    double slapFc = 1500 + sltone * 7600;
    double slapC = 1 - exp(-2 * pi * min(slapFc, sr * 0.35) / sr);
    double slapLpL = gtrSlapLpL + (slapNoiseL - gtrSlapLpL) * slapC;
    double slapLpR = gtrSlapLpR + (slapNoiseR - gtrSlapLpR) * slapC;
    gtrSlapLpL = slapLpL;
    gtrSlapLpR = slapLpR;
    double clLoFc = 1200 + sltone * 1600;
    double clHiFc = 3600 + sltone * 3200;
    double clLoC = 1 - exp(-2 * pi * min(clLoFc, sr * 0.27) / sr);
    double clHiC = 1 - exp(-2 * pi * min(clHiFc, sr * 0.36) / sr);
    double clLoL = gtrClackLoL + (slapNoiseL - gtrClackLoL) * clLoC;
    gtrClackLoL = clLoL;
    double clLoR = gtrClackLoR + (slapNoiseR - gtrClackLoR) * clLoC;
    gtrClackLoR = clLoR;
    double clHiL = gtrClackHiL + (slapNoiseL - gtrClackHiL) * clHiC;
    gtrClackHiL = clHiL;
    double clHiR = gtrClackHiR + (slapNoiseR - gtrClackHiR) * clHiC;
    gtrClackHiR = clHiR;
    double clackBandL = clHiL - clLoL;
    double clackBandR = clHiR - clLoR;
    double snapFc = 3000 + sltone * 4600;
    double snapC = 1 - exp(-2 * pi * min(snapFc, sr * 0.36) / sr);
    double snapLpL = gtrSnapLpL + (slapNoiseL - gtrSnapLpL) * snapC;
    gtrSnapLpL = snapLpL;
    double snapLpR = gtrSnapLpR + (slapNoiseR - gtrSnapLpR) * snapC;
    gtrSnapLpR = snapLpR;
    double snapHiL = slapNoiseL - snapLpL;
    double snapHiR = slapNoiseR - snapLpR;
    double thumbL = (sin(2 * pi * gpL) * 0.52 + sin(4 * pi * gpL) * 0.31 +
                     sin(6 * pi * gpL) * 0.17) *
                    thumbEnv;
    double thumbR = (sin(2 * pi * gpR) * 0.52 + sin(4 * pi * gpR) * 0.30 +
                     sin(6 * pi * gpR) * 0.18) *
                    thumbEnv;
    double bounceL = (sin(2 * pi * gpL) * 0.58 + sin(4 * pi * gpL) * 0.29 +
                      sin(2 * pi * wrap(gpL * 2.013, 0, 1)) * 0.13) *
                     bounceEnv;
    double bounceR = (sin(2 * pi * gpR) * 0.58 + sin(4 * pi * gpR) * 0.28 +
                      sin(2 * pi * wrap(gpR * 2.017, 0, 1)) * 0.14) *
                     bounceEnv;
    double clackL =
        (clackBandL * 0.18 + sin(2 * pi * wrap(gpL * 8.0, 0, 1)) * 0.20 +
         sin(2 * pi * wrap(gpL * 11.0, 0, 1)) * 0.16) *
        clackEnv;
    double clackR =
        (clackBandR * 0.18 + sin(2 * pi * wrap(gpR * 8.0, 0, 1)) * 0.20 +
         sin(2 * pi * wrap(gpR * 11.0, 0, 1)) * 0.16) *
        clackEnv;
    double popL = (snapHiL * 0.14 + sin(2 * pi * wrap(gpL * 5.0, 0, 1)) * 0.18 +
                   sin(2 * pi * wrap(gpL * 9.0, 0, 1)) * 0.32) *
                  popEnv;
    double popR = (snapHiR * 0.14 + sin(2 * pi * wrap(gpR * 5.0, 0, 1)) * 0.18 +
                   sin(2 * pi * wrap(gpR * 9.0, 0, 1)) * 0.32) *
                  popEnv;
    double slapVel = 0.30 + 0.66 * vm;
    double slapBodyL = (thumbL * thamt + bounceL * (0.40 + 0.42 * thamt) +
                        clackL * clamt * 0.30 + popL * popamt * 0.18) *
                       slapmix * slapVel;
    double slapBodyR = (thumbR * thamt + bounceR * (0.40 + 0.42 * thamt) +
                        clackR * clamt * 0.30 + popR * popamt * 0.18) *
                       slapmix * slapVel;
    double slapDirectL =
        (clackL * clamt * 0.52 + popL * popamt * 0.60) * slapmix * slapVel;
    double slapDirectR =
        (clackR * clamt * 0.52 + popR * popamt * 0.60) * slapmix * slapVel;
    slapDirectL = tanh(slapDirectL * (1.0 + slapmix * 1.35)) * 0.56;
    slapDirectR = tanh(slapDirectR * (1.0 + slapmix * 1.35)) * 0.56;
    double rawgL = stringL + pkn + fbsig + thumpL + slapBodyL;
    double rawgR = stringR - pkn * 0.38 + fbsig + thumpR + slapBodyR;
    double bodyfc = (480 + body * 3900 + brt * 4800 + mat * 1500) * bodyColor;
    double gbc = 1 - exp(-2 * pi * min(bodyfc, sr * 0.35) / sr);
    double gbl = gtrbodyL + (rawgL - gtrbodyL) * gbc;
    double gbr = gtrbodyR + (rawgR - gtrbodyR) * gbc;
    gtrbodyL = gbl;
    gtrbodyR = gbr;
    double acLoFc = 70 + 120 * (1 - bsize);
    double acHiFc = 250 + 330 * (1 - bsize);
    double acLoC = 1 - exp(-2 * pi * acLoFc / sr);
    double acHiC = 1 - exp(-2 * pi * acHiFc / sr);
    double acLoL = gtrAcLoL + (gbl - gtrAcLoL) * acLoC;
    gtrAcLoL = acLoL;
    double acLoR = gtrAcLoR + (gbr - gtrAcLoR) * acLoC;
    gtrAcLoR = acLoR;
    double acHiL = gtrAcHiL + (gbl - gtrAcHiL) * acHiC;
    gtrAcHiL = acHiL;
    double acHiR = gtrAcHiR + (gbr - gtrAcHiR) * acHiC;
    gtrAcHiR = acHiR;
    double acBandL = acHiL - acLoL;
    double acBandR = acHiR - acLoR;
    airFc = 2600 + 3100 * mat;
    airC = 1 - exp(-2 * pi * min(airFc, sr * 0.30) / sr);
    airLpL = gtrAirL + (gbl - gtrAirL) * airC;
    gtrAirL = airLpL;
    airLpR = gtrAirR + (gbr - gtrAirR) * airC;
    gtrAirR = airLpR;
    double airL = gbl - airLpL;
    double airR = gbr - airLpR;
    double bodyResAmt = bair * (0.18 + 0.50 * body);
    double directBodyL =
        gbl + acBandL * bodyResAmt + airL * bair * (0.04 + 0.12 * mat);
    double directBodyR =
        gbr + acBandR * bodyResAmt + airR * bair * (0.04 + 0.12 * mat);
    double ptype = clamp(p.gtr_pickup_type, 0, 2);
    double psingle = clamp(1 - ptype, 0, 1);
    double phumb = clamp(ptype - 1, 0, 1);
    double pp90 = clamp(1 - psingle - phumb, 0, 1);
    double pout = clamp(p.gtr_pickup_out, 0, 100) * 0.01;
    double typeFc = 9800 * psingle + 6500 * pp90 + 4300 * phumb;
    double puFc =
        clamp(typeFc * (0.72 + 0.54 * pup), 1200, min(13500, sr * 0.38));
    double puC = 1 - exp(-2 * pi * puFc / sr);
    double puLpL = gtrPickupL + (directBodyL - gtrPickupL) * puC;
    gtrPickupL = puLpL;
    double puLpR = gtrPickupR + (directBodyR - gtrPickupR) * puC;
    gtrPickupR = puLpR;
    double directBlend = (0.52 + 0.42 * pup) * psingle +
                         (0.30 + 0.42 * pup) * pp90 +
                         (0.14 + 0.30 * pup) * phumb;
    double typeGain = (0.58 + 0.42 * pout) * psingle +
                      (0.82 + 0.66 * pout) * pp90 +
                      (0.98 + 0.98 * pout) * phumb;
    double typeMid = 1 + pp90 * 0.22 + phumb * 0.30;
    double pickupL = (puLpL * (1 - directBlend) + directBodyL * directBlend) *
                     typeGain * typeMid;
    double pickupR = (puLpR * (1 - directBlend) + directBodyR * directBlend) *
                     typeGain * typeMid;
    pickupL = pickupL + slapDirectL * (0.48 + 0.30 * pup);
    pickupR = pickupR + slapDirectR * (0.48 + 0.30 * pup);
    double directL = tanh(pickupL * (0.92 + 0.16 * bair)) * 0.94;
    double directR = tanh(pickupR * (0.92 + 0.16 * bair)) * 0.94;
    double finalgL = directL;
    double finalgR = directR;
    double gm = clamp(p.gtr_mix, 0, 100) * 0.01;
    gtrL = finalgL * gm * (0.50 + 0.52 * vm);
    gtrR = finalgR * gm * (0.50 + 0.52 * vm);
  }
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
    y1 = v1 + os1;
    s1 = y1 + v1;
    double v2 = (y1 - os2) * ga;
    y2 = v2 + os2;
    s2 = y2 + v2;
    double v3 = (y2 - os3) * ga;
    y3 = v3 + os3;
    s3 = y3 + v3;
    double v4 = (y3 - os4) * ga;
    y4 = v4 + os4;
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
  double orgsidepost =
      orgside * 7 * clamp(p.organ_mix * 0.01, 0, 1) * 0.095 * veout * vscale;
  double preL =
      leftDc(mainpre + orgsidepost + strL * modelamp + brsig * modelamp +
             pnoL * modelamp + gtrL * veout * vscale +
             (plL + windSig + malSig + modalSig + boreSig + percSig + fxSig +
              ensL + voiceL + timpSig + impL) *
                 menvg +
             pcmL + ssideL + ssedgeL);
  double preR = rightDc(
      mainpre - orgsidepost + strR * modelamp + brsig * modelamp +
      pnoR * modelamp + gtrR * veout * vscale +
      (plR + windSig * 0.985 + malSigR + modalSig * 0.985 + boreSig * 0.992 +
       percSig * 0.98 + fxSig * 0.97 + ensR + voiceR + timpSig * 0.985 + impR) *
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
    pk = max(abs(preL), abs(preR));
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
  gtrWGL.advance();
  gtrWGR.advance();
  strPizzWGL.advance();
  strPizzWGR.advance();
  pnoWg1.advance();
  pnoWg2.advance();
  pnoWg3.advance();
  hitImpRoomL.advance();
  hitImpRoomR.advance();
  pipeWG.advance();
  return result;
}
Stereo Drive::process(double samplerate, const Parameters &p, Stereo input) {
  Stereo result;
  double sr = samplerate;
  double xL = input.left;
  double xR = input.right;
  double routeVintage = clamp(p.gtr_fx_route, 0, 1);

  double fxMaster = clamp(p.gtr_fx_master, 0, 1);
  double pedOn = clamp(p.gtr_pedal_on, 0, 1) * fxMaster;
  double pedType = clamp(p.gtr_pedal_type, 0, 4);
  double pedDrv = clamp(p.gtr_pedal_drive, 0, 100) * 0.01;
  double pedTone = clamp(p.gtr_pedal_tone, 0, 100) * 0.01;
  double pedLevel = clamp(p.gtr_pedal_level, 0, 100) * 0.01;

  double pBoost = clamp(1 - abs(pedType - 0), 0, 1);
  double pCrunch = clamp(1 - abs(pedType - 1), 0, 1);
  double pOD = clamp(1 - abs(pedType - 2), 0, 1);
  double pDist = clamp(1 - abs(pedType - 3), 0, 1);
  double pFuzz = clamp(1 - abs(pedType - 4), 0, 1);

  double boostSatL = tanh(xL * (1.0 + pedDrv * 2.8));
  double boostSatR = tanh(xR * (1.0 + pedDrv * 2.8));
  double boostL =
      mix(xL, boostSatL, 0.10 + pedDrv * 0.22) * (1.0 + pedDrv * 0.42);
  double boostR =
      mix(xR, boostSatR, 0.10 + pedDrv * 0.22) * (1.0 + pedDrv * 0.42);

  double crG = 1.10 + pedDrv * 7.2;
  double crAsymL = xL + 0.095 * xL * abs(xL);
  double crAsymR = xR + 0.086 * xR * abs(xR);
  double crSatL = tanh(crAsymL * crG);
  double crSatR = tanh(crAsymR * crG);
  double crWet = 0.22 + pedDrv * 0.60;
  double crDynL = clamp(abs(xL) * (1.15 + pedDrv * 2.0), 0, 1);
  double crDynR = clamp(abs(xR) * (1.15 + pedDrv * 2.0), 0, 1);
  double crMixL = crWet * (0.72 + 0.28 * crDynL);
  double crMixR = crWet * (0.72 + 0.28 * crDynR);
  double crunchL = mix(xL, crSatL, crMixL) * 1.02;
  double crunchR = mix(xR, crSatR, crMixR) * 1.02;

  double pbias = 0.022 + pedDrv * 0.050;
  double podG = 2.2 + pedDrv * 17.5;
  double pod1L = tanh((xL + pbias) * podG) - tanh(pbias * podG);
  double pod1R = tanh((xR + pbias * 0.92) * podG) - tanh(pbias * 0.92 * podG);
  double odPedL = tanh((pod1L - pbias * 0.38) * (1.8 + pedDrv * 6.5)) +
                  tanh(pbias * 0.38 * (1.8 + pedDrv * 6.5));
  double odPedR = tanh((pod1R - pbias * 0.34) * (1.8 + pedDrv * 6.5)) +
                  tanh(pbias * 0.34 * (1.8 + pedDrv * 6.5));
  odPedL = odPedL * 0.86;
  odPedR = odPedR * 0.86;

  double pdG = 3.2 + pedDrv * 28.0;
  double pdPreL = (xL + pbias * 0.55) * pdG;
  double pdPreR = (xR + pbias * 0.48) * pdG;
  double distPedL = clamp(pdPreL, -1.05, 1.05) * 0.82;
  double distPedR = clamp(pdPreR, -1.05, 1.05) * 0.82;
  distPedL = tanh(distPedL * 1.55) * 0.93;
  distPedR = tanh(distPedR * 1.55) * 0.93;

  double pfG = 5.5 + pedDrv * 42.0;
  double fuzzCoreL = tanh(tanh((xL + 0.060) * pfG) * 6.5);
  double fuzzCoreR = tanh(tanh((xR + 0.054) * pfG) * 6.5);
  double fuzzGateL = clamp(abs(xL) * (7.0 + pedDrv * 7.0), 0, 1);
  double fuzzGateR = clamp(abs(xR) * (7.0 + pedDrv * 7.0), 0, 1);
  double fuzzPedL = fuzzCoreL * (0.50 + 0.50 * fuzzGateL) * 0.78;
  double fuzzPedR = fuzzCoreR * (0.50 + 0.50 * fuzzGateR) * 0.78;

  double boostComp = 0.895 - 0.060 * pedDrv;
  double crunchComp = 0.925 - 0.050 * pedDrv;
  double odComp = 0.885 - 0.040 * pedDrv;
  double distComp = 0.855 - 0.030 * pedDrv;
  double fuzzComp = 0.825 - 0.020 * pedDrv;

  double pedRawL = boostL * pBoost * boostComp +
                   crunchL * pCrunch * crunchComp + odPedL * pOD * odComp +
                   distPedL * pDist * distComp + fuzzPedL * pFuzz * fuzzComp;
  double pedRawR = boostR * pBoost * boostComp +
                   crunchR * pCrunch * crunchComp + odPedR * pOD * odComp +
                   distPedR * pDist * distComp + fuzzPedR * pFuzz * fuzzComp;

  double boostFc = 2800 + pedTone * 9300;
  double crunchFc = 1900 + pedTone * 8000;
  double odFc = 1450 + pedTone * 6800;
  double distFc = 2100 + pedTone * 8600;
  double fuzzFc = 1050 + pedTone * 5700;
  double pedFc = boostFc * pBoost + crunchFc * pCrunch + odFc * pOD +
                 distFc * pDist + fuzzFc * pFuzz;
  double pedC =
      1 - exp(-2 * pi * clamp(pedFc, 1000, min(12000, sr * 0.34)) / sr);
  double pedFiltL = pedalLpL + (pedRawL - pedalLpL) * pedC;
  pedalLpL = pedFiltL;
  double pedFiltR = pedalLpR + (pedRawR - pedalLpR) * pedC;
  pedalLpR = pedFiltR;

  double pedOutGain = 0.45 + pedLevel * 1.35;
  double pedL = pedFiltL * pedOutGain;
  double pedR = pedFiltR * pedOutGain;

  double srcL = mix(xL, pedL, pedOn);
  double srcR = mix(xR, pedR, pedOn);

  double wahManual = clamp(p.gtr_wah_manual_on, 0, 1);
  double wahPos = clamp(p.gtr_wah_pos, 0, 100) * 0.01;
  double wahSens = clamp(p.gtr_wah_sens, 0, 100) * 0.01;
  double wahAuto = clamp(p.gtr_wah_amt, 0, 100) * 0.01;
  double wahQn = clamp(p.gtr_wah_q, 0, 100) * 0.01;
  double wahRange = clamp(p.gtr_wah_range, 0, 100) * 0.01;
  double wahAtk = clamp(p.gtr_wah_attack, 0, 100) * 0.01;
  double wahRel = clamp(p.gtr_wah_release, 0, 100) * 0.01;
  double wabs = max(abs(srcL), abs(srcR));
  double watkMs = 2 + wahAtk * 78;
  double wrelMs = 35 + wahRel * 765;
  double watkC = 1 - exp(-1 / (watkMs * 0.001 * sr));
  double wrelC = 1 - exp(-1 / (wrelMs * 0.001 * sr));
  double wenv = wahEnvH;
  if (wabs > wenv)
    wenv = wenv + (wabs - wenv) * watkC;
  else
    wenv = wenv + (wabs - wenv) * wrelC;
  wahEnvH = wenv;
  double autoBase = 0.06 + wahPos * 0.20;
  double autoMove = clamp(wenv * (1.0 + 4.8 * wahSens), 0, 1);
  double autoPos = clamp(autoBase + autoMove * (0.30 + 0.70 * wahRange), 0, 1);
  double targetPos = autoPos;
  if (wahManual > 0.5)
    targetPos = wahPos;
  double wsm = wahPosSmooth;
  double wsmC = 1 - exp(-1 / (0.020 * sr));
  wsm = wsm + (targetPos - wsm) * wsmC;
  wahPosSmooth = wsm;
  double heel = 360;
  double toe = 1750 + wahRange * 850;
  double wfc = heel * pow(max(toe / heel, 1.01), wsm);
  double wQ = 1.05 + wahQn * 3.15;
  double wg = tan(pi * clamp(wfc, 250, min(2700, sr * 0.18)) / sr);
  double wk = 1 / max(wQ, 0.8);
  double wa1 = 1 / (1 + wg * (wg + wk));
  double wa2 = wg * wa1;
  double wa3 = wg * wa2;
  double wv3L = srcL - wahSv2L;
  double wv1L = wa1 * wahSv1L + wa2 * wv3L;
  double wv2L = wahSv2L + wa2 * wahSv1L + wa3 * wv3L;
  wahSv1L = 2 * wv1L - wahSv1L;
  wahSv2L = 2 * wv2L - wahSv2L;
  double wv3R = srcR - wahSv2R;
  double wv1R = wa1 * wahSv1R + wa2 * wv3R;
  double wv2R = wahSv2R + wa2 * wahSv1R + wa3 * wv3R;
  wahSv1R = 2 * wv1R - wahSv1R;
  wahSv2R = 2 * wv2R - wahSv2R;
  double wahGain = 1.75 + wahQn * 2.20;
  double wahL =
      tanh((wv1L * wahGain + wv2L * 0.14 + srcL * 0.08) * 1.08) * 0.96;
  double wahR =
      tanh((wv1R * wahGain + wv2R * 0.14 + srcR * 0.08) * 1.08) * 0.96;
  double manualWet = wahManual * 0.94;
  double autoWet = (1 - wahManual) * wahAuto * 0.92;
  double wahActive = max(manualWet, autoWet) * fxMaster;
  srcL = mix(srcL, wahL, wahActive);
  srcR = mix(srcR, wahR, wahActive);
  double prePm = clamp(p.post_phs_mix, 0, 100) * 0.01 * routeVintage * fxMaster;
  if (prePm > 0.0001) {
    double prePr = 0.035 + clamp(p.post_phs_rate, 0, 100) * 0.024;
    double prePd = clamp(p.post_phs_depth, 0, 100) * 0.01;
    double prePfb = clamp(p.post_phs_fb, 0, 100) * 0.0050;
    double prePp = prePhPh;
    prePhPh = wrap(prePp + prePr / sr, 0, 1);
    double preAa = clamp(
        0.11 + prePd * 0.72 * (0.5 + 0.5 * sin(2 * pi * prePp)), 0.07, 0.88);

    double preInL = srcL + prePhFbL * prePfb;
    double pre1L = -preAa * preInL + prePh1L;
    prePh1L = preInL + preAa * pre1L;
    double pre2L = -preAa * pre1L + prePh2L;
    prePh2L = pre1L + preAa * pre2L;
    double pre3L = -preAa * pre2L + prePh3L;
    prePh3L = pre2L + preAa * pre3L;
    double pre4L = -preAa * pre3L + prePh4L;
    prePh4L = pre3L + preAa * pre4L;
    prePhFbL = pre4L;

    double preAaR =
        clamp(0.11 + prePd * 0.72 *
                         (0.5 + 0.5 * sin(2 * pi * wrap(prePp + 0.19, 0, 1))),
              0.07, 0.88);
    double preInR = srcR + prePhFbR * prePfb;
    double pre1R = -preAaR * preInR + prePh1R;
    prePh1R = preInR + preAaR * pre1R;
    double pre2R = -preAaR * pre1R + prePh2R;
    prePh2R = pre1R + preAaR * pre2R;
    double pre3R = -preAaR * pre2R + prePh3R;
    prePh3R = pre2R + preAaR * pre3R;
    double pre4R = -preAaR * pre3R + prePh4R;
    prePh4R = pre3R + preAaR * pre4R;
    prePhFbR = pre4R;

    double prePhL = tanh((pre4L - srcL * 0.50) * 1.42) * 0.94;
    double prePhR = tanh((pre4R - srcR * 0.50) * 1.42) * 0.94;
    srcL = mix(srcL, prePhL, clamp(prePm * 1.08, 0, 1));
    srcR = mix(srcR, prePhR, clamp(prePm * 1.08, 0, 1));
  }

  double ampOn = clamp(p.gtr_amp_on, 0, 1) * clamp(p.gtr_amp_master, 0, 1);
  double drv = clamp(p.gtr_drive, 0, 100) * 0.01;
  double mode = clamp(p.gtr_amp_mode, 0, 2);
  double master = clamp(p.gtr_amp_level, 0, 100) * 0.01;
  double sag = clamp(p.gtr_amp_sag, 0, 100) * 0.01;

  double absx = max(abs(xL), abs(xR));
  double envC = 1 - exp(-1 / (0.018 * sr));
  double envF = envFollow + (absx - envFollow) * envC;
  envFollow = envF;

  double tight = clamp(p.gtr_tight, 0, 100) * 0.01;
  double hpFc = 48 + 320 * tight;
  double hpC = 1 - exp(-2 * pi * hpFc / sr);
  double tl = tightLpL + (srcL - tightLpL) * hpC;
  tightLpL = tl;
  double tr = tightLpR + (srcR - tightLpR) * hpC;
  tightLpR = tr;
  double inL = mix(srcL, srcL - tl, tight * 0.94);
  double inR = mix(srcR, srcR - tr, tight * 0.94);

  double wClean = clamp(1 - mode, 0, 1);
  double wDist = clamp(mode - 1, 0, 1);
  double wOD = clamp(1 - wClean - wDist, 0, 1);

  double atype = clamp(p.gtr_amp_type, 0, 4);
  double at0 = clamp(1 - abs(atype - 0), 0, 1);
  double at1 = clamp(1 - abs(atype - 1), 0, 1);
  double at2 = clamp(1 - abs(atype - 2), 0, 1);
  double at3 = clamp(1 - abs(atype - 3), 0, 1);
  double at4 = clamp(1 - abs(atype - 4), 0, 1);
  double ampPreMul =
      1.00 * at0 + 0.92 * at1 + 1.08 * at2 + 0.88 * at3 + 0.80 * at4;
  double ampGainMul =
      1.00 * at0 + 1.08 * at1 + 0.96 * at2 + 1.12 * at3 + 1.22 * at4;
  double ampSagMul =
      1.00 * at0 + 1.16 * at1 + 0.92 * at2 + 1.04 * at3 + 0.82 * at4;
  double ampPresMul =
      1.00 * at0 + 0.90 * at1 + 1.08 * at2 + 1.12 * at3 + 1.18 * at4;
  double ampBassBias =
      0.00 * at0 + 0.05 * at1 - 0.02 * at2 + 0.00 * at3 - 0.04 * at4;
  double ampMidBias =
      0.00 * at0 + 0.03 * at1 + 0.05 * at2 + 0.08 * at3 + 0.10 * at4;
  double ampTrebBias =
      0.00 * at0 - 0.05 * at1 + 0.04 * at2 + 0.02 * at3 + 0.05 * at4;

  double preFc = (10000 * wClean + 7000 * wOD + 5200 * wDist) * ampPreMul;
  preFc = preFc * (1 - 0.18 * drv);
  double preC =
      1 - exp(-2 * pi * clamp(preFc, 2200, min(12000, sr * 0.34)) / sr);
  double pL = preLpL + (inL - preLpL) * preC;
  preLpL = pL;
  double pR = preLpR + (inR - preLpR) * preC;
  preLpR = pR;

  double cbias = 0.012;
  double cG = (1.1 + drv * 5.4) * ampGainMul;
  double cleanL = (tanh((pL + cbias) * cG) - tanh(cbias * cG)) * 0.92;
  double cleanR =
      (tanh((pR + cbias * 0.92) * cG) - tanh(cbias * 0.92 * cG)) * 0.92;

  double obias = 0.032;
  double oG1 = (2.4 + drv * 17.0) * ampGainMul;
  double o1L = tanh((pL + obias) * oG1) - tanh(obias * oG1);
  double o1R = tanh((pR + obias * 0.91) * oG1) - tanh(obias * 0.91 * oG1);
  double oG2 = 2.0 + drv * 9.0;
  double o2L = tanh((o1L - obias * 0.36) * oG2) + tanh(obias * 0.36 * oG2);
  double o2R = tanh((o1R - obias * 0.31) * oG2) + tanh(obias * 0.31 * oG2);
  double odL = o2L * 0.82;
  double odR = o2R * 0.82;

  double dbias = 0.048;
  double dG1 = (3.4 + drv * 28.0) * ampGainMul;
  double d1L = tanh((pL + dbias) * dG1) - tanh(dbias * dG1);
  double d1R = tanh((pR + dbias * 0.90) * dG1) - tanh(dbias * 0.90 * dG1);
  double dG2 = 2.8 + drv * 16.0;
  double d2L = tanh((d1L - dbias * 0.50) * dG2) + tanh(dbias * 0.50 * dG2);
  double d2R = tanh((d1R - dbias * 0.44) * dG2) + tanh(dbias * 0.44 * dG2);
  double dG3 = 1.9 + drv * 8.5;
  double distL = tanh(d2L * dG3) * 0.76;
  double distR = tanh(d2R * dG3) * 0.76;

  double preToneL = cleanL * wClean + odL * wOD + distL * wDist;
  double preToneR = cleanR * wClean + odR * wOD + distR * wDist;

  double bass = clamp(clamp(p.gtr_amp_bass, 0, 100) * 0.01 + ampBassBias, 0, 1);
  double mids = clamp(clamp(p.gtr_amp_mid, 0, 100) * 0.01 + ampMidBias, 0, 1);
  double treb =
      clamp(clamp(p.gtr_amp_treble, 0, 100) * 0.01 + ampTrebBias, 0, 1);

  double bg = 0.32 + 1.36 * bass;
  double mg = 0.24 + 1.52 * mids;
  double tg = 0.28 + 1.40 * treb;

  double loC = 1 - exp(-2 * pi * 160 / sr);
  double midC = 1 - exp(-2 * pi * 1800 / sr);

  double loL = toneLoL + (preToneL - toneLoL) * loC;
  toneLoL = loL;
  double loR = toneLoR + (preToneR - toneLoR) * loC;
  toneLoR = loR;
  double midLpL = toneMidL + (preToneL - toneMidL) * midC;
  toneMidL = midLpL;
  double midLpR = toneMidR + (preToneR - toneMidR) * midC;
  toneMidR = midLpR;

  double midBandL = midLpL - loL;
  double midBandR = midLpR - loR;
  double hiBandL = preToneL - midLpL;
  double hiBandR = preToneR - midLpR;

  double toneCtl = clamp(p.gtr_tone, 0, 100) * 0.01;
  double toneL =
      (loL * bg + midBandL * mg + hiBandL * tg * (0.44 + 0.96 * toneCtl)) *
      0.74;
  double toneR =
      (loR * bg + midBandR * mg + hiBandR * tg * (0.44 + 0.96 * toneCtl)) *
      0.74;

  double scoop = clamp(p.gtr_scoop, 0, 100) * 0.01;
  toneL = toneL - midBandL * scoop * 0.64;
  toneR = toneR - midBandR * scoop * 0.64;

  double powG = 1.3 + master * 2.4 + drv * (0.9 + 1.4 * wOD + 2.2 * wDist);
  double powerL = tanh(toneL * powG);
  double powerR = tanh(toneR * powG);

  double sagAmt =
      sag * (0.08 + drv * (0.12 + 0.18 * wOD + 0.28 * wDist)) * ampSagMul;
  double sagGain = 1 - clamp(envF * sagAmt, 0, 0.42);
  powerL = powerL * sagGain;
  powerR = powerR * sagGain;

  double pres = clamp(clamp(p.gtr_presence, 0, 100) * 0.01 * ampPresMul, 0, 1);
  powerL = powerL + hiBandL * pres * (0.08 + 0.18 * wOD + 0.27 * wDist);
  powerR = powerR + hiBandR * pres * (0.08 + 0.18 * wOD + 0.27 * wDist);

  double tremOn = clamp(p.gtr_trem_on, 0, 1) * fxMaster;
  double tremDepth = clamp(p.gtr_trem_depth, 0, 100) * 0.01;
  double tremRate = 0.45 + clamp(p.gtr_trem_rate, 0, 100) * 0.115;
  double tp = tremPh;
  tremPh = wrap(tp + tremRate / sr, 0, 1);
  double tremShape =
      1 - tremDepth * (0.15 + 0.85 * (0.5 + 0.5 * sin(2 * pi * tp)));
  double tremPre = mix(1, tremShape, tremOn * routeVintage);
  powerL = powerL * tremPre;
  powerR = powerR * tremPre;

  double ctype = clamp(p.gtr_cab_type, 0, 3);
  double c1 = clamp(1 - abs(ctype - 0), 0, 1);
  double c2 = clamp(1 - abs(ctype - 1), 0, 1);
  double c3 = clamp(1 - abs(ctype - 2), 0, 1);
  double c4 = clamp(1 - abs(ctype - 3), 0, 1);

  double micpos = clamp(p.gtr_mic_pos, 0, 100) * 0.01;
  double micdist = clamp(p.gtr_mic_dist, 0, 100) * 0.01;
  double mtype = clamp(p.gtr_mic_type, 0, 2);
  double mdyn = clamp(1 - mtype, 0, 1);
  double mrib = clamp(mtype - 1, 0, 1);
  double mcond = clamp(1 - mdyn - mrib, 0, 1);
  double micHighMul = 1.00 * mdyn + 1.18 * mcond + 0.68 * mrib;
  double micGainMul = 1.00 * mdyn + 1.06 * mcond + 0.94 * mrib;
  double proxMul = 1.00 * mdyn + 0.74 * mcond + 1.16 * mrib;
  double cabctl = clamp(p.gtr_cab, 0, 100) * 0.01;

  double cabLow = 70 * c1 + 82 * c2 + 94 * c3 + 42 * c4;
  double cabHigh = 6800 * c1 + 5350 * c2 + 4200 * c3 + 5600 * c4;
  cabHigh = cabHigh * (1 - 0.32 * micpos) * (0.85 + 0.18 * (1 - cabctl));
  cabHigh = cabHigh * (1 - 0.16 * micdist);

  double cabHpC = 1 - exp(-2 * pi * cabLow / sr);
  double hpLpL = cabHpL + (powerL - cabHpL) * cabHpC;
  cabHpL = hpLpL;
  double hpLpR = cabHpR + (powerR - cabHpR) * cabHpC;
  cabHpR = hpLpR;
  double cabInL = powerL - hpLpL;
  double cabInR = powerR - hpLpR;

  double cabLpC =
      1 - exp(-2 * pi * clamp(cabHigh, 2000, min(9000, sr * 0.34)) / sr);
  double cab1L = cabLp1L + (cabInL - cabLp1L) * cabLpC;
  cabLp1L = cab1L;
  double cab1R = cabLp1R + (cabInR - cabLp1R) * cabLpC;
  cabLp1R = cab1R;

  double cabLp2C =
      1 - exp(-2 * pi * clamp(cabHigh * 0.76, 1700, min(7300, sr * 0.33)) / sr);
  double cab2L = cabLp2L + (cab1L - cabLp2L) * cabLp2C;
  cabLp2L = cab2L;
  double cab2R = cabLp2R + (cab1R - cabLp2R) * cabLp2C;
  cabLp2R = cab2R;

  double cabres = clamp(p.gtr_cabres, 0, 100) * 0.01;
  double resFc = 155 * c1 + 126 * c2 + 102 * c3 + 78 * c4;
  double resC = 1 - exp(-2 * pi * resFc / sr);
  double resL = cabResL + (cab2L - cabResL) * resC;
  cabResL = resL;
  double resR = cabResR + (cab2R - cabResR) * resC;
  cabResR = resR;
  double cabL = cab2L + resL * cabres * (0.16 + 0.36 * c3 + 0.28 * c4);
  double cabR = cab2R + resR * cabres * (0.16 + 0.36 * c3 + 0.28 * c4);

  double micFc = (11200 - 5400 * micdist - 2600 * micpos) * micHighMul;
  double micC =
      1 - exp(-2 * pi * clamp(micFc, 2400, min(13000, sr * 0.35)) / sr);
  double mL = micLpL + (cabL - micLpL) * micC;
  micLpL = mL;
  double mR = micLpR + (cabR - micLpR) * micC;
  micLpR = mR;

  double proximity =
      1 + (1 - micdist) * (0.05 + 0.13 * c3 + 0.10 * c4) * proxMul;
  mL = mL * proximity * micGainMul;
  mR = mR * proximity * micGainMul;

  double spk = clamp(p.gtr_spk_breakup, 0, 100) * 0.01;
  double spkAmt = spk * (0.14 + 0.30 * drv + 0.20 * wOD + 0.32 * wDist);
  double brkL = tanh(mL * (1 + spkAmt * 3.8));
  double brkR = tanh(mR * (1 + spkAmt * 3.8));
  double ampL = mix(mL, brkL, spkAmt * 0.54);
  double ampR = mix(mR, brkR, spkAmt * 0.54);

  double fizz = clamp(p.gtr_fizz, 0, 100) * 0.01;
  ampL = ampL + (powerL - cab1L) * fizz * 0.022;
  ampR = ampR + (powerR - cab1R) * fizz * 0.022;
  double cabMaster = clamp(p.gtr_cab_master, 0, 1);
  ampL = mix(powerL, ampL, cabMaster);
  ampR = mix(powerR, ampR, cabMaster);

  double ampScale = 0.30 + master * 1.15;
  ampL = ampL * ampScale;
  ampR = ampR * ampScale;

  double finalL = mix(srcL, ampL, ampOn);
  double finalR = mix(srcR, ampR, ampOn);
  double tremPost = mix(1, tremShape, tremOn * (1 - routeVintage));
  finalL = finalL * tremPost;
  finalR = finalR * tremPost;

  double beq1 = 1 - exp(-2 * pi * 160 / sr);
  double beq2 = 1 - exp(-2 * pi * 850 / sr);
  double beq3 = 1 - exp(-2 * pi * min(3900, sr * 0.19) / sr);
  double b160L = busEq160L + (finalL - busEq160L) * beq1;
  busEq160L = b160L;
  double b160R = busEq160R + (finalR - busEq160R) * beq1;
  busEq160R = b160R;
  double b850L = busEq850L + (finalL - busEq850L) * beq2;
  busEq850L = b850L;
  double b850R = busEq850R + (finalR - busEq850R) * beq2;
  busEq850R = b850R;
  double b3900L = busEq3900L + (finalL - busEq3900L) * beq3;
  busEq3900L = b3900L;
  double b3900R = busEq3900R + (finalR - busEq3900R) * beq3;
  busEq3900R = b3900R;

  double bloL = b160L;
  double bloR = b160R;
  double bbodyL = b850L - b160L;
  double bbodyR = b850R - b160R;
  double bpresL = b3900L - b850L;
  double bpresR = b3900R - b850R;
  double bairL = finalL - b3900L;
  double bairR = finalR - b3900R;

  double bglo = dbtoa((clamp(p.toneeq_low, 0, 100) - 50) * 0.30);
  double bgbody = dbtoa((clamp(p.toneeq_body, 0, 100) - 50) * 0.30);
  double bgpres = dbtoa((clamp(p.toneeq_pres, 0, 100) - 50) * 0.30);
  double bgair = dbtoa((clamp(p.toneeq_air, 0, 100) - 50) * 0.30);

  double busEqL =
      bloL * bglo + bbodyL * bgbody + bpresL * bgpres + bairL * bgair;
  double busEqR =
      bloR * bglo + bbodyR * bgbody + bpresR * bgpres + bairR * bgair;

  double bcam = clamp(p.comp_amt, 0, 100) * 0.01;
  double busL = busEqL;
  double busR = busEqR;
  if (bcam > 0.001) {
    double bpk = max(abs(busEqL), abs(busEqR));
    double benv = busCompEnv;
    double batms = 0.35 + clamp(p.comp_attack, 0, 100) * 0.30;
    double brlms = 30 + clamp(p.comp_release, 0, 100) * 5.7;
    double bcatk = 1 - exp(-1 / (batms * 0.001 * sr));
    double bcrel = 1 - exp(-1 / (brlms * 0.001 * sr));
    if (bpk > benv)
      benv = benv + (bpk - benv) * bcatk;
    else
      benv = benv + (bpk - benv) * bcrel;
    busCompEnv = benv;
    double bthr = 0.58 - 0.48 * bcam;
    double bratio = 1 + 17 * bcam;
    double btarget = 1;
    if (benv > bthr)
      btarget = pow(bthr / max(benv, 0.00001), 1 - 1 / bratio);
    double bcg = busCompGain;
    double bgcoef = btarget < bcg ? bcatk : bcrel;
    bcg = bcg + (btarget - bcg) * bgcoef;
    busCompGain = bcg;
    double bmup = dbtoa(clamp(p.comp_makeup, 0, 100) * 0.18);
    busL = busEqL * bcg * bmup;
    busR = busEqR * bcg * bmup;
  }

  finalL = busL;
  finalR = busR;
  result.left = finalL;
  result.right = finalR;
  return result;
}
Stereo Effects::process(double samplerate, const Parameters &p, Stereo input) {
  Stereo result;
  double sr = samplerate;
  double xL = input.left;
  double xR = input.right;
  double routeVintage = clamp(p.post_fx_route, 0, 1);
  double wetL = 0;
  double wetR = 0;

  double cm = clamp(p.post_cho_mix, 0, 100) * 0.01;
  if (cm > 0.0001) {
    double cr = 0.06 + clamp(p.post_cho_rate, 0, 100) * 0.038;
    double cd = clamp(p.post_cho_depth, 0, 100) * 0.01;
    double cp = choPh;
    choPh = wrap(cp + cr / sr, 0, 1);
    double cb = 0.0065 * sr;
    double cdep = (0.001 + 0.010 * cd) * sr;
    double ctL = clamp(cb + cdep * (0.5 + 0.5 * sin(2 * pi * cp)), 1, 4000);
    double ctR = clamp(
        cb + cdep * (0.5 + 0.5 * sin(2 * pi * wrap(cp + 0.31, 0, 1))), 1, 4000);
    double cL = choL.read(ctL);
    double cR = choR.read(ctR);
    choL.write(xL);
    choR.write(xR);
    wetL = wetL + (cL - xL * 0.22) * cm * 1.18;
    wetR = wetR + (cR - xR * 0.22) * cm * 1.18;
  }

  double fm = clamp(p.post_flg_mix, 0, 100) * 0.01;
  if (fm > 0.0001) {
    double fr = 0.05 + clamp(p.post_flg_rate, 0, 100) * 0.028;
    double fd = clamp(p.post_flg_depth, 0, 100) * 0.01;
    double ffb = clamp(p.post_flg_fb, 0, 100) * 0.0078;
    double fp = flgPh;
    flgPh = wrap(fp + fr / sr, 0, 1);
    double fb = 0.0012 * sr;
    double fdep = (0.0004 + 0.0065 * fd) * sr;
    double ftL = clamp(fb + fdep * (0.5 + 0.5 * sin(2 * pi * fp)), 1, 3900);
    double ftR = clamp(
        fb + fdep * (0.5 + 0.5 * sin(2 * pi * wrap(fp + 0.18, 0, 1))), 1, 3900);
    double fL = flgL.read(ftL);
    double fR = flgR.read(ftR);
    flgL.write(xL + fL * ffb);
    flgR.write(xR + fR * ffb);
    wetL = wetL + (fL - xL * 0.68) * fm * 1.18;
    wetR = wetR + (fR - xR * 0.68) * fm * 1.18;
  }

  double pm = clamp(p.post_phs_mix, 0, 100) * 0.01 * (1 - routeVintage);
  if (pm > 0.0001) {
    double pr = 0.04 + clamp(p.post_phs_rate, 0, 100) * 0.025;
    double pd = clamp(p.post_phs_depth, 0, 100) * 0.01;
    double pfb = clamp(p.post_phs_fb, 0, 100) * 0.0055;
    double pp = phsPh;
    phsPh = wrap(pp + pr / sr, 0, 1);
    double aa =
        clamp(0.12 + pd * 0.70 * (0.5 + 0.5 * sin(2 * pi * pp)), 0.08, 0.86);

    double piL = xL + phFbL * pfb;
    double y1 = -aa * piL + ph1L;
    ph1L = piL + aa * y1;
    double y2 = -aa * y1 + ph2L;
    ph2L = y1 + aa * y2;
    double y3 = -aa * y2 + ph3L;
    ph3L = y2 + aa * y3;
    double y4 = -aa * y3 + ph4L;
    ph4L = y3 + aa * y4;
    phFbL = y4;

    double aaR = clamp(
        0.12 + pd * 0.70 * (0.5 + 0.5 * sin(2 * pi * wrap(pp + 0.23, 0, 1))),
        0.08, 0.86);
    double piR = xR + phFbR * pfb;
    double z1 = -aaR * piR + ph1R;
    ph1R = piR + aaR * z1;
    double z2 = -aaR * z1 + ph2R;
    ph2R = z1 + aaR * z2;
    double z3 = -aaR * z2 + ph3R;
    ph3R = z2 + aaR * z3;
    double z4 = -aaR * z3 + ph4R;
    ph4R = z3 + aaR * z4;
    phFbR = z4;

    wetL = wetL + (y4 - xL * 0.62) * pm * 1.10;
    wetR = wetR + (z4 - xR * 0.62) * pm * 1.10;
  }

  double dm = clamp(p.post_dly_mix, 0, 100) * 0.01;
  if (dm > 0.0001) {
    double dt = 0.035 + clamp(p.post_dly_time, 0, 100) * 0.0175;
    double dfb = clamp(p.post_dly_fb, 0, 100) * 0.0086;
    double ds = clamp(dt * sr, 1, 95000);
    double dL = dlyL.read(ds);
    double dR = dlyR.read(clamp(ds * 1.011, 1, 95000));
    dlyL.write(xL + dR * dfb);
    dlyR.write(xR + dL * dfb);
    wetL = wetL + dL * dm * 0.96;
    wetR = wetR + dR * dm * 0.96;
  }

  double rm = clamp(p.post_rev_mix, 0, 100) * 0.01;
  if (rm > 0.0001) {
    double rs0 = clamp(p.post_rev_size, 0, 100) * 0.01;
    double rd0 = clamp(p.post_rev_damp, 0, 100) * 0.01;
    double rtype = clamp(p.post_rev_type, 0, 4);
    double rt0 = clamp(1 - abs(rtype - 0), 0, 1);
    double rt1 = clamp(1 - abs(rtype - 1), 0, 1);
    double rt2 = clamp(1 - abs(rtype - 2), 0, 1);
    double rt3 = clamp(1 - abs(rtype - 3), 0, 1);
    double rt4 = clamp(1 - abs(rtype - 4), 0, 1);
    double rs =
        clamp(rs0 + 0.02 * rt1 + 0.12 * rt2 - 0.18 * rt3 + 0.18 * rt4, 0, 1);
    double rd =
        clamp(rd0 - 0.10 * rt1 - 0.18 * rt2 + 0.05 * rt3 - 0.28 * rt4, 0, 1);
    double rfb = (0.50 + 0.40 * rs) * (1.00 * rt0 + 0.88 * rt1 + 1.04 * rt2 +
                                       0.58 * rt3 + 1.07 * rt4);
    double rscale =
        1.00 * rt0 + 0.58 * rt1 + 0.88 * rt2 + 0.52 * rt3 + 1.06 * rt4;
    double r1 = (0.045 + 0.120 * rs) * sr * rscale;
    double r2 = (0.061 + 0.153 * rs) * sr * rscale;
    double r3 = (0.079 + 0.181 * rs) * sr * rscale;
    double r4 = (0.097 + 0.211 * rs) * sr * rscale;
    double aL = rvAL.read(clamp(r1, 1, 95000));
    double aR = rvAR.read(clamp(r2, 1, 95000));
    double bL = rvBL.read(clamp(r3, 1, 95000));
    double bR = rvBR.read(clamp(r4, 1, 95000));
    double dc = 0.04 + 0.36 * (1 - rd);
    double daL = rvDampAL + (aL - rvDampAL) * dc;
    rvDampAL = daL;
    double daR = rvDampAR + (aR - rvDampAR) * dc;
    rvDampAR = daR;
    double dbL = rvDampBL + (bL - rvDampBL) * dc;
    rvDampBL = dbL;
    double dbR = rvDampBR + (bR - rvDampBR) * dc;
    rvDampBR = dbR;
    rvAL.write(xL * 0.40 + (dbR - daR) * rfb * 0.62);
    rvAR.write(xR * 0.40 + (dbL - daL) * rfb * 0.62);
    rvBL.write(xL * 0.32 + (daR + dbR) * rfb * 0.54);
    rvBR.write(xR * 0.32 + (daL + dbL) * rfb * 0.54);
    double rvGate = mix(1, clamp((abs(xL) + abs(xR)) * 7.5, 0, 1), rt3);
    double shimmerL = (aL - daL + bL - dbL) * 0.30 * rt4;
    double shimmerR = (aR - daR + bR - dbR) * 0.30 * rt4;
    wetL = wetL + ((aL + bL + aR * 0.32 + bR * 0.18) * 0.88 + shimmerL * 1.34) *
                      rm * rvGate;
    wetR = wetR + ((aR + bR + aL * 0.32 + bL * 0.18) * 0.88 + shimmerR * 1.34) *
                      rm * rvGate;
  }

  double fxMaster = clamp(p.post_fx_master, 0, 1);
  result.left = tanh(wetL * 1.14) * fxMaster;
  result.right = tanh(wetR * 1.14) * fxMaster;
  choL.advance();
  choR.advance();
  flgL.advance();
  flgR.advance();
  dlyL.advance();
  dlyR.advance();
  rvAL.advance();
  rvAR.advance();
  rvBL.advance();
  rvBR.advance();
  return result;
}
