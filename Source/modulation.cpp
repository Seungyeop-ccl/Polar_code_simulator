#include "modulation.h"
#include <algorithm>

MOD::MOD() {
    paddedWord = NULL;
    paddedLLR = NULL;
}

MOD :: ~MOD() {
    if (paddedWord)
        delete[] paddedWord;
    if (paddedLLR)
        delete[] paddedLLR;
}

void MOD::Init(int txCodeLen, int nSymbol, int nModBits) {
    this->nModBits = nModBits;
    this->txCodeLen = txCodeLen;
    this->nSymbol = nSymbol;

    paddedWord = new int[nSymbol * nModBits];
    paddedLLR = new double[nSymbol * nModBits];
}

void MOD::ModulationFrame(int* txSequence, complex* symbolOutput) {
    memset(paddedWord, 0, nSymbol * nModBits * sizeof(int));
    memcpy(paddedWord, txSequence, txCodeLen * sizeof(int));

    for (int i = 0; i < nSymbol; i++)
        symbolOutput[i] = Modulation((paddedWord + i * nModBits));
}

complex MOD::Modulation(int* bitSegment) {
    if (nModBits == 1)
        return ModBPSK(bitSegment);
    else if (nModBits == 2)
        return ModQPSK(bitSegment);
    else if (nModBits == 4)
        return Mod16QAM(bitSegment);
    else if (nModBits == 6)
        return Mod64QAM(bitSegment);
    else if (nModBits == 8)
        return Mod256QAM(bitSegment);
    else if (nModBits == 10)
        return Mod1024QAM(bitSegment);
    else {
        cout << "error" << endl;
        return complex(0.0, 0.0);
    }
}

complex MOD::ModBPSK(int* bitSegment) {
    complex ans;
    if (bitSegment[0] == 0)
        ans.re = 1.0;
    else if (bitSegment[0] == 1)
        ans.re = -1.0;

    ans.im = 0.0;

    return ans;
}
complex MOD::ModQPSK(int* bitSegment) {
    complex ans;
    if (bitSegment[0] == 0)
        ans.re = 1.0;
    else if (bitSegment[0] == 1)
        ans.re = -1.0;

    if (bitSegment[1] == 0)
        ans.im = 1.0;
    else if (bitSegment[1] == 1)
        ans.im = -1.0;
    ans /= sqrt(2.);
    return ans;
}
complex MOD::Mod16QAM(int* bitSegment) {
    complex ans;
    // 표준 mapping을 따름
    if (*(bitSegment) == 0)
        if (*(bitSegment + 2) == 0)         ans.re = 1.0;
        else if (*(bitSegment + 2) == 1)      ans.re = 3.0;
    if (*(bitSegment) == 1)
        if (*(bitSegment + 2) == 0)          ans.re = -1.0;
        else if (*(bitSegment + 2) == 1)      ans.re = -3.0;

    if (*(bitSegment + 1) == 0)
        if (*(bitSegment + 3) == 0)         ans.im = 1.0;
        else if (*(bitSegment + 3) == 1)      ans.im = 3.0;
    if (*(bitSegment + 1) == 1)
        if (*(bitSegment + 3) == 0)         ans.im = -1.0;
        else if (*(bitSegment + 3) == 1)      ans.im = -3.0;

    ans /= sqrt(10.);
    return ans;
}
complex MOD::Mod64QAM(int* bitSegment) {
    complex ans;
    // real
    if (*(bitSegment) == 0) {
        if (*(bitSegment + 2) == 0) {
            if (*(bitSegment + 4) == 0)         ans.re = 3.0;
            else if (*(bitSegment + 4) == 1)   ans.re = 1.0;
        }
        else if (*(bitSegment + 2) == 1) {
            if (*(bitSegment + 4) == 0)         ans.re = 5.0;
            else if (*(bitSegment + 4) == 1)   ans.re = 7.0;
        }
    }
    else if (*(bitSegment) == 1) {
        if (*(bitSegment + 2) == 0) {
            if (*(bitSegment + 4) == 0)         ans.re = -3.0;
            else if (*(bitSegment + 4) == 1)   ans.re = -1.0;
        }
        else if (*(bitSegment + 2) == 1) {
            if (*(bitSegment + 4) == 0)         ans.re = -5.0;
            else if (*(bitSegment + 4) == 1)   ans.re = -7.0;
        }
    }
    // imaginary 
    if (*(bitSegment + 1) == 0) {
        if (*(bitSegment + 3) == 0) {
            if (*(bitSegment + 5) == 0)         ans.im = 3.0;
            else if (*(bitSegment + 5) == 1)   ans.im = 1.0;
        }
        else if (*(bitSegment + 3) == 1) {
            if (*(bitSegment + 5) == 0)         ans.im = 5.0;
            else if (*(bitSegment + 5) == 1)   ans.im = 7.0;
        }
    }
    else if (*(bitSegment + 1) == 1) {
        if (*(bitSegment + 3) == 0) {
            if (*(bitSegment + 5) == 0)         ans.im = -3.0;
            else if (*(bitSegment + 5) == 1)   ans.im = -1.0;
        }
        else if (*(bitSegment + 3) == 1) {
            if (*(bitSegment + 5) == 0)         ans.im = -5.0;
            else if (*(bitSegment + 5) == 1)   ans.im = -7.0;
        }
    }
    // normalization (symbol power = 1.0)
    ans /= sqrt(42.);
    return ans;

}

complex MOD::Mod256QAM(int* bitSegment) {
    complex ans;

    // Real part calculation
    if (*(bitSegment) == 0) {
        if (*(bitSegment + 2) == 0) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0)        ans.re = 5.0;
                else if (*(bitSegment + 6) == 1)   ans.re = 7.0;
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0)        ans.re = 3.0;
                else if (*(bitSegment + 6) == 1)   ans.re = 1.0;
            }
        }
        else if (*(bitSegment + 2) == 1) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0)        ans.re = 11.0;
                else if (*(bitSegment + 6) == 1)   ans.re = 9.0;
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0)        ans.re = 13.0;
                else if (*(bitSegment + 6) == 1)   ans.re = 15.0;
            }
        }
    }
    else if (*(bitSegment) == 1) {
        if (*(bitSegment + 2) == 0) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0)        ans.re = -5.0;
                else if (*(bitSegment + 6) == 1)   ans.re = -7.0;
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0)        ans.re = -3.0;
                else if (*(bitSegment + 6) == 1)   ans.re = -1.0;
            }
        }
        else if (*(bitSegment + 2) == 1) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0)        ans.re = -11.0;
                else if (*(bitSegment + 6) == 1)   ans.re = -9.0;
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0)        ans.re = -13.0;
                else if (*(bitSegment + 6) == 1)   ans.re = -15.0;
            }
        }
    }

    // Imaginary part calculation
    if (*(bitSegment + 1) == 0) {
        if (*(bitSegment + 3) == 0) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0)        ans.im = 5.0;
                else if (*(bitSegment + 7) == 1)   ans.im = 7.0;
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0)        ans.im = 3.0;
                else if (*(bitSegment + 7) == 1)   ans.im = 1.0;
            }
        }
        else if (*(bitSegment + 3) == 1) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0)        ans.im = 11.0;
                else if (*(bitSegment + 7) == 1)   ans.im = 9.0;
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0)        ans.im = 13.0;
                else if (*(bitSegment + 7) == 1)   ans.im = 15.0;
            }
        }
    }
    else if (*(bitSegment + 1) == 1) {
        if (*(bitSegment + 3) == 0) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0)        ans.im = -5.0;
                else if (*(bitSegment + 7) == 1)   ans.im = -7.0;
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0)        ans.im = -3.0;
                else if (*(bitSegment + 7) == 1)   ans.im = -1.0;
            }
        }
        else if (*(bitSegment + 3) == 1) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0)        ans.im = -11.0;
                else if (*(bitSegment + 7) == 1)   ans.im = -9.0;
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0)        ans.im = -13.0;
                else if (*(bitSegment + 7) == 1)   ans.im = -15.0;
            }
        }
    }

    // Normalization (symbol power = 1.0)
    ans /= sqrt(170.);

    return ans;
}

complex MOD::Mod1024QAM(int* bitSegment) {
    complex ans;

    // **Real part mapping**
    if (*(bitSegment) == 0) {
        if (*(bitSegment + 2) == 0) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = 11.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 9.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = 13.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 15.0;
                }
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = 5.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 7.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = 3.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 1.0;
                }
            }
        }
        else if (*(bitSegment + 2) == 1) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = 21.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 23.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = 19.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 17.0;
                }
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = 27.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 25.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = 29.0;
                    else if (*(bitSegment + 8) == 1) ans.re = 31.0;
                }
            }
        }
    }
    else if (*(bitSegment) == 1) {
        if (*(bitSegment + 2) == 0) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = -11.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -9.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = -13.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -15.0;
                }
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = -5.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -7.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = -3.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -1.0;
                }
            }
        }
        else if (*(bitSegment + 2) == 1) {
            if (*(bitSegment + 4) == 0) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = -21.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -23.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = -19.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -17.0;
                }
            }
            else if (*(bitSegment + 4) == 1) {
                if (*(bitSegment + 6) == 0) {
                    if (*(bitSegment + 8) == 0)      ans.re = -27.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -25.0;
                }
                else if (*(bitSegment + 6) == 1) {
                    if (*(bitSegment + 8) == 0)      ans.re = -29.0;
                    else if (*(bitSegment + 8) == 1) ans.re = -31.0;
                }
            }
        }
    }
    // **Imaginary part mapping**
    if (*(bitSegment + 1) == 0) {
        if (*(bitSegment + 3) == 0) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = 11.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 9.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = 13.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 15.0;
                }
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = 5.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 7.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = 3.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 1.0;
                }
            }
        }
        else if (*(bitSegment + 3) == 1) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = 21.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 23.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = 19.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 17.0;
                }
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = 27.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 25.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = 29.0;
                    else if (*(bitSegment + 9) == 1) ans.im = 31.0;
                }
            }
        }
    }
    else if (*(bitSegment + 1) == 1) {
        if (*(bitSegment + 3) == 0) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = -11.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -9.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = -13.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -15.0;
                }
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = -5.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -7.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = -3.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -1.0;
                }
            }
        }
        else if (*(bitSegment + 3) == 1) {
            if (*(bitSegment + 5) == 0) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = -21.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -23.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = -19.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -17.0;
                }
            }
            else if (*(bitSegment + 5) == 1) {
                if (*(bitSegment + 7) == 0) {
                    if (*(bitSegment + 9) == 0)      ans.im = -27.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -25.0;
                }
                else if (*(bitSegment + 7) == 1) {
                    if (*(bitSegment + 9) == 0)      ans.im = -29.0;
                    else if (*(bitSegment + 9) == 1) ans.im = -31.0;
                }
            }
        }
    }
    // **Normalization (symbol power = 1.0)**
    ans /= sqrt(682.);
    return ans;
}




void MOD::DemodulationFrame(complex* receivedSeq, double* LLRoutput, complex* chGain, double SNR) {
    int i;
    double scaling;

    if (nModBits == 1) {
        // scaling term for making LLRs 
        scaling = 4. * pow(10., 0.1 * SNR); // 2/sigma^2 = 4/sigma_n^2
        for (i = 0; i < nSymbol; i++)
            DemodBPSK((receivedSeq + i), (paddedLLR + i), (chGain + i), scaling);
    }
    else if (nModBits == 2) {
        scaling = 4. / sqrt(2.) * pow(10., 0.1 * SNR); // 2/sigma^2 * 1/sqrt(2) = 4/sigma_n^2 *1/sqrt(2)
        for (i = 0; i < nSymbol; i++) {
            DemodQPSK((receivedSeq + i), (paddedLLR + 2 * i), (chGain + i), scaling);
        }
    }
    else if (nModBits == 4) {
        scaling = 4. / sqrt(10.) * pow(10., 0.1 * SNR); // 2/sigma^2*1/sqrt(10) = 4/sigma_n^2 * 1/sqrt(10.)
        for (i = 0; i < nSymbol; i++) {
            Demod16QAM((receivedSeq + i), (paddedLLR + 4 * i), (chGain + i), scaling);
        }
    }
    else if (nModBits == 6) {
        scaling = 4. / sqrt(42.) * pow(10., 0.1 * SNR); // 2/sigma^2*1/sqrt(42) = 4/sigma_n^2 * 1/sqrt(42.)
        for (i = 0; i < nSymbol; i++) {
            Demod64QAM((receivedSeq + i), (paddedLLR + 6 * i), (chGain + i), scaling);
        }
    }
    else if (nModBits == 8) {
        scaling = 4. / sqrt(170.) * pow(10., 0.1 * SNR);
        for (i = 0; i < nSymbol; i++) {
            Demod256QAM((receivedSeq + i), (paddedLLR + 8 * i), (chGain + i), scaling);
        }
    }
    else if (nModBits == 10) {
        scaling = 4. / sqrt(682.) * pow(10., 0.1 * SNR);
        for (i = 0; i < nSymbol; i++) {
            Demod1024QAM((receivedSeq + i), (paddedLLR + 10 * i), (chGain + i), scaling);
        }
    }
    else
        fprintf(stdout, "Modulation order %d is wrong!\n", nModBits);

    memcpy(LLRoutput, paddedLLR, txCodeLen * sizeof(double));
}

void MOD::DemodBPSK(complex* rSymbol, double* LLRout, complex* chGain, double scaling) {
    complex compenstd;
    compenstd = rSymbol[0] * chGain[0].conj(); // channel[0].norm();
    LLRout[0] = compenstd * scaling;
}

void MOD::DemodQPSK(complex* rSymbol, double* LLRout, complex* chGain, double scaling) {
    complex compenstd;
    compenstd = rSymbol[0] * chGain[0].conj();
    LLRout[0] = compenstd.re * scaling;
    LLRout[1] = compenstd.im * scaling;
}

void MOD::Demod16QAM(complex* rSymbol, double* LLRout, complex* chGain, double scaling) {
    complex compenstd;
    double x, y, ref;
    compenstd = rSymbol[0] * chGain[0].conj();
    ref = chGain[0] * chGain[0].conj() * 1. / sqrt(10.);
    x = compenstd.re;
    y = compenstd.im;

    // Bit LLRs associated with real axis

    if (x < -2. * ref) {
        LLRout[0] = (2. * x + 2. * ref) * scaling;
        LLRout[2] = (2. * ref - fabs(x)) * scaling;
    }
    else if (x < 0. * ref) {
        LLRout[0] = x * scaling;
        LLRout[2] = (2. * ref - fabs(x)) * scaling;
    }
    else if (x < 2. * ref) {
        LLRout[0] = x * scaling;
        LLRout[2] = (2. * ref - fabs(x)) * scaling;
    }
    else {
        LLRout[0] = (2. * x - 2. * ref) * scaling;
        LLRout[2] = (2. * ref - fabs(x)) * scaling;
    }


    // Bit LLRs associated with imag. axis
    if (y < -2. * ref) {
        LLRout[1] = (2. * y + 2. * ref) * scaling;
        LLRout[3] = (2. * ref - fabs(y)) * scaling;
    }
    else if (y < 0. * ref) {
        LLRout[1] = y * scaling;
        LLRout[3] = (2. * ref - fabs(y)) * scaling;
    }
    else if (y < 2. * ref) {
        LLRout[1] = y * scaling;
        LLRout[3] = (2. * ref - fabs(y)) * scaling;
    }
    else {
        LLRout[1] = (2. * y - 2. * ref) * scaling;
        LLRout[3] = (2. * ref - fabs(y)) * scaling;
    }

    for (int i = 0; i < 4; i++) {
        if (LLRout[i] > maxLLR)
            LLRout[i] = maxLLR;
        else if (LLRout[i] < -maxLLR)
            LLRout[i] = -maxLLR;
    }
}

void MOD::Demod64QAM(complex* rSymbol, double* LLRout, complex* chGain, double scaling) {
    complex compenstd;
    double x, y, ref;
    compenstd = rSymbol[0] * chGain[0].conj();
    ref = chGain[0] * chGain[0].conj() * 1. / sqrt(42.);
    x = compenstd.re;
    y = compenstd.im;

    // Bit LLRs associated with real axis
    if (x < -6. * ref) {
        LLRout[0] = (4. * x + 12. * ref) * scaling;
        LLRout[2] = (2. * x + 10. * ref) * scaling;
        LLRout[4] = (1. * x + 6. * ref) * scaling;
    }
    else if (x < -4. * ref) {
        LLRout[0] = (3. * x + 6. * ref) * scaling;
        LLRout[2] = (1. * x + 4. * ref) * scaling;
        LLRout[4] = (1. * x + 6. * ref) * scaling;
    }
    else if (x < -2. * ref) {
        LLRout[0] = (2. * x + 2. * ref) * scaling;
        LLRout[2] = (1. * x + 4. * ref) * scaling;
        LLRout[4] = -(1. * x + 2. * ref) * scaling;
    }
    else if (x < 0. * ref) {
        LLRout[0] = x * scaling;
        LLRout[2] = (2. * x + 6. * ref) * scaling;
        LLRout[4] = (1. * fabs(x) - 2. * ref) * scaling;
    }
    else if (x < 2. * ref) {
        LLRout[0] = x * scaling;
        LLRout[2] = (6. * ref - 2. * x) * scaling;
        LLRout[4] = (1. * fabs(x) - 2. * ref) * scaling;
    }
    else if (x < 4. * ref) {
        LLRout[0] = (2. * x - 2. * ref) * scaling;
        LLRout[2] = (4. * ref - x) * scaling;
        LLRout[4] = (1. * x - 2. * ref) * scaling;
    }
    else if (x < 6. * ref) {
        LLRout[0] = (3. * x - 6. * ref) * scaling;
        LLRout[2] = (4. * ref - x) * scaling;
        LLRout[4] = (6. * ref - 1. * x) * scaling;
    }
    else {
        LLRout[0] = (4. * x - 12. * ref) * scaling;
        LLRout[2] = (10. * ref - 2. * x) * scaling;
        LLRout[4] = (6. * ref - 1. * x) * scaling;
    }
    //LLRout[4] = (2 * ref - fabs(4. * ref - fabs(x))) * scaling;

    // Bit LLRs associated with imag. axis 
    if (y < -6. * ref) {
        LLRout[1] = (4. * y + 12. * ref) * scaling;
        LLRout[3] = (2. * y + 10. * ref) * scaling;
        LLRout[5] = (1. * y + 6. * ref) * scaling;
    }
    else if (y < -4. * ref) {
        LLRout[1] = (3. * y + 6. * ref) * scaling;
        LLRout[3] = (1. * y + 4. * ref) * scaling;
        LLRout[5] = (1. * y + 6. * ref) * scaling;
    }
    else if (y < -2. * ref) {
        LLRout[1] = (2. * y + 2. * ref) * scaling;
        LLRout[3] = (1. * y + 4. * ref) * scaling;
        LLRout[5] = -(1. * y + 2. * ref) * scaling;
    }
    else if (y < 0. * ref) {
        LLRout[1] = y * scaling;
        LLRout[3] = (2. * y + 6. * ref) * scaling;
        LLRout[5] = (1. * fabs(y) - 2. * ref);
    }
    else if (y < 2. * ref) {
        LLRout[1] = y * scaling;
        LLRout[3] = (6. * ref - 2. * y) * scaling;
        LLRout[5] = (1. * fabs(y) - 2. * ref) * scaling;
    }
    else if (y < 4. * ref) {
        LLRout[1] = (2. * y - 2. * ref) * scaling;
        LLRout[3] = (4. * ref - y) * scaling;
        LLRout[5] = (1. * y - 2. * ref) * scaling;
    }
    else if (y < 6. * ref) {
        LLRout[1] = (3. * y - 6. * ref) * scaling;
        LLRout[3] = (4. * ref - y) * scaling;
        LLRout[5] = (6. * ref - 1. * y) * scaling;
    }
    else {
        LLRout[1] = (4. * y - 12. * ref) * scaling;
        LLRout[3] = (10. * ref - 2. * y) * scaling;
        LLRout[5] = (6. * ref - 1. * y) * scaling;
    }

    for (int i = 0; i < 6; i++) {
        if (LLRout[i] > maxLLR)
            LLRout[i] = maxLLR;
        else if (LLRout[i] < -maxLLR)
            LLRout[i] = -maxLLR;
    }
}

void MOD::Demod256QAM(complex* rSymbol, double* LLRout, complex* chGain, double scaling) {
    complex compenstd;
    double x, y, ref;
    compenstd = rSymbol[0] * chGain[0].conj();
    ref = chGain[0] * chGain[0].conj() * 1. / sqrt(170.); // Normalization factor for 256QAM
    x = compenstd.re;
    y = compenstd.im;

    // Bit LLRs associated with real axis (bits 0, 2, 4, 6)
    if (x < -14. * ref) {//1
        LLRout[0] = (8. * x + 56. * ref) * scaling;
        LLRout[2] = (4. * x + 44. * ref) * scaling;
        LLRout[4] = (2. * x + 26. * ref) * scaling;
        LLRout[6] = (1. * x + 14. * ref) * scaling;
    }
    else if (x < -12. * ref) {//2
        LLRout[0] = (7. * x + 42. * ref) * scaling;
        LLRout[2] = (3. * x + 30. * ref) * scaling;
        LLRout[4] = (1. * x + 12. * ref) * scaling;
        LLRout[6] = (1. * x + 14. * ref) * scaling;
    }
    else if (x < -10. * ref) {//3
        LLRout[0] = (6. * x + 30. * ref) * scaling;
        LLRout[2] = (2. * x + 18. * ref) * scaling;
        LLRout[4] = (1. * x + 12. * ref) * scaling;
        LLRout[6] = -(1. * x + 10. * ref) * scaling;
    }
    else if (x < -8. * ref) {//4
        LLRout[0] = (5. * x + 20. * ref) * scaling;
        LLRout[2] = (1. * x + 8. * ref) * scaling;
        LLRout[4] = (2. * x + 22. * ref) * scaling;
        LLRout[6] = -(1. * x + 10. * ref) * scaling;
    }
    else if (x < -6. * ref) {//5
        LLRout[0] = (4. * x + 12. * ref) * scaling;
        LLRout[2] = (1. * x + 8. * ref) * scaling;
        LLRout[4] = -(2. * x + 10. * ref) * scaling;
        LLRout[6] = (1. * x + 6. * ref) * scaling;
    }
    else if (x < -4. * ref) {//6
        LLRout[0] = (3. * x + 6. * ref) * scaling;
        LLRout[2] = (2. * x + 14. * ref) * scaling;
        LLRout[4] = -(1. * x + 4. * ref) * scaling;
        LLRout[6] = (1. * x + 6. * ref) * scaling;
    }
    else if (x < -2. * ref) {//7
        LLRout[0] = (2. * x + 2. * ref) * scaling;
        LLRout[2] = (3. * x + 18. * ref) * scaling;
        LLRout[4] = -(1. * x + 4. * ref) * scaling;
        LLRout[6] = -(1. * x + 2. * ref) * scaling;
    }
    else if (x < 0. * ref) {//8
        LLRout[0] = x * scaling;
        LLRout[2] = (4. * x + 20. * ref) * scaling;
        LLRout[4] = -(2. * x + 6. * ref) * scaling;
        LLRout[6] = -(1. * x + 2. * ref) * scaling;
    }
    else if (x < 2. * ref) {//9
        LLRout[0] = x * scaling;
        LLRout[2] = -(4. * x - 20. * ref) * scaling;
        LLRout[4] = (2. * x - 6. * ref) * scaling;
        LLRout[6] = (1. * x - 2. * ref) * scaling;
    }
    else if (x < 4. * ref) {//10
        LLRout[0] = (2. * x - 2. * ref) * scaling;
        LLRout[2] = -(3. * x - 18. * ref) * scaling;
        LLRout[4] = (1. * x - 4. * ref) * scaling;
        LLRout[6] = (1. * x - 2. * ref) * scaling;
    }
    else if (x < 6. * ref) {//11
        LLRout[0] = (3. * x - 6. * ref) * scaling;
        LLRout[2] = -(2. * x - 14. * ref) * scaling;
        LLRout[4] = (1. * x - 4. * ref) * scaling;
        LLRout[6] = -(1. * x - 6. * ref) * scaling;
    }
    else if (x < 8. * ref) {//12
        LLRout[0] = (4. * x - 12. * ref) * scaling;
        LLRout[2] = -(1. * x - 8. * ref) * scaling;
        LLRout[4] = (2. * x - 10. * ref) * scaling;
        LLRout[6] = -(1. * x - 6. * ref) * scaling;
    }
    else if (x < 10. * ref) {//13
        LLRout[0] = (5. * x - 20. * ref) * scaling;
        LLRout[2] = -(1. * x - 8. * ref) * scaling;
        LLRout[4] = -(2. * x - 22. * ref) * scaling;
        LLRout[6] = (1. * x - 10. * ref) * scaling;
    }
    else if (x < 12. * ref) {//14
        LLRout[0] = (6. * x - 30. * ref) * scaling;
        LLRout[2] = -(2. * x - 18. * ref) * scaling;
        LLRout[4] = -(1. * x - 12. * ref) * scaling;
        LLRout[6] = (1. * x - 10. * ref) * scaling;
    }
    else if (x < 14. * ref) {//15
        LLRout[0] = (7. * x - 42. * ref) * scaling;
        LLRout[2] = -(3. * x - 30. * ref) * scaling;
        LLRout[4] = -(1. * x - 12. * ref) * scaling;
        LLRout[6] = -(1. * x - 14. * ref) * scaling;
    }
    else {//16
        LLRout[0] = (8. * x - 56. * ref) * scaling;
        LLRout[2] = -(4. * x - 44. * ref) * scaling;
        LLRout[4] = -(2. * x - 26. * ref) * scaling;
        LLRout[6] = -(1. * x - 14. * ref) * scaling;
    }

    // Bit LLRs associated with imaginary axis (bits 1, 3, 5, 7)
    if (y < -14. * ref) {//1
        LLRout[1] = (8. * y + 56. * ref) * scaling;
        LLRout[3] = (4. * y + 44. * ref) * scaling;
        LLRout[5] = (2. * y + 26. * ref) * scaling;
        LLRout[7] = (1. * y + 14. * ref) * scaling;
    }
    else if (y < -12. * ref) {//2
        LLRout[1] = (7. * y + 42. * ref) * scaling;
        LLRout[3] = (3. * y + 30. * ref) * scaling;
        LLRout[5] = (1. * y + 12. * ref) * scaling;
        LLRout[7] = (1. * y + 14. * ref) * scaling;
    }
    else if (y < -10. * ref) {//3
        LLRout[1] = (6. * y + 30. * ref) * scaling;
        LLRout[3] = (2. * y + 18. * ref) * scaling;
        LLRout[5] = (1. * y + 12. * ref) * scaling;
        LLRout[7] = -(1. * y + 10. * ref) * scaling;
    }
    else if (y < -8. * ref) {//4
        LLRout[1] = (5. * y + 20. * ref) * scaling;
        LLRout[3] = (1. * y + 8. * ref) * scaling;
        LLRout[5] = (2. * y + 22. * ref) * scaling;
        LLRout[7] = -(1. * y + 10. * ref) * scaling;
    }
    else if (y < -6. * ref) {//5
        LLRout[1] = (4. * y + 12. * ref) * scaling;
        LLRout[3] = (1. * y + 8. * ref) * scaling;
        LLRout[5] = -(2. * y + 10. * ref) * scaling;
        LLRout[7] = (1. * y + 6. * ref) * scaling;
    }
    else if (y < -4. * ref) {//6
        LLRout[1] = (3. * y + 6. * ref) * scaling;
        LLRout[3] = (2. * y + 14. * ref) * scaling;
        LLRout[5] = -(1. * y + 4. * ref) * scaling;
        LLRout[7] = (1. * y + 6. * ref) * scaling;
    }
    else if (y < -2. * ref) {//7
        LLRout[1] = (2. * y + 2. * ref) * scaling;
        LLRout[3] = (3. * y + 18. * ref) * scaling;
        LLRout[5] = -(1. * y + 4. * ref) * scaling;
        LLRout[7] = -(1. * y + 2. * ref) * scaling;
    }
    else if (y < 0. * ref) {//8
        LLRout[1] = y * scaling;
        LLRout[3] = (4. * y + 20. * ref) * scaling;
        LLRout[5] = -(2. * y + 6. * ref) * scaling;
        LLRout[7] = -(1. * y + 2. * ref) * scaling;
    }
    else if (y < 2. * ref) {//9
        LLRout[1] = y * scaling;
        LLRout[3] = -(4. * y - 20. * ref) * scaling;
        LLRout[5] = (2. * y - 6. * ref) * scaling;
        LLRout[7] = (1. * y - 2. * ref) * scaling;
    }
    else if (y < 4. * ref) {//10
        LLRout[1] = (2. * y - 2. * ref) * scaling;
        LLRout[3] = -(3. * y - 18. * ref) * scaling;
        LLRout[5] = (1. * y - 4. * ref) * scaling;
        LLRout[7] = (1. * y - 2. * ref) * scaling;
    }
    else if (y < 6. * ref) {//11
        LLRout[1] = (3. * y - 6. * ref) * scaling;
        LLRout[3] = -(2. * y - 14. * ref) * scaling;
        LLRout[5] = (1. * y - 4. * ref) * scaling;
        LLRout[7] = -(1. * y - 6. * ref) * scaling;
    }
    else if (y < 8. * ref) {//12
        LLRout[1] = (4. * y - 12. * ref) * scaling;
        LLRout[3] = -(1. * y - 8. * ref) * scaling;
        LLRout[5] = (2. * y - 10. * ref) * scaling;
        LLRout[7] = -(1. * y - 6. * ref) * scaling;
    }
    else if (y < 10. * ref) {//13
        LLRout[1] = (5. * y - 20. * ref) * scaling;
        LLRout[3] = -(1. * y - 8. * ref) * scaling;
        LLRout[5] = -(2. * y - 22. * ref) * scaling;
        LLRout[7] = (1. * y - 10. * ref) * scaling;
    }
    else if (y < 12. * ref) {//14
        LLRout[1] = (6. * y - 30. * ref) * scaling;
        LLRout[3] = -(2. * y - 18. * ref) * scaling;
        LLRout[5] = -(1. * y - 12. * ref) * scaling;
        LLRout[7] = (1. * y - 10. * ref) * scaling;
    }
    else if (y < 14. * ref) {//15
        LLRout[1] = (7. * y - 42. * ref) * scaling;
        LLRout[3] = -(3. * y - 30. * ref) * scaling;
        LLRout[5] = -(1. * y - 12. * ref) * scaling;
        LLRout[7] = -(1. * y - 14. * ref) * scaling;
    }
    else {//16
        LLRout[1] = (8. * y - 56. * ref) * scaling;
        LLRout[3] = -(4. * y - 44. * ref) * scaling;
        LLRout[5] = -(2. * y - 26. * ref) * scaling;
        LLRout[7] = -(1. * y - 14. * ref) * scaling;
    }

    // Clip LLRs to avoid overflow
    for (int i = 0; i < 8; i++) {
        if (LLRout[i] > maxLLR)
            LLRout[i] = maxLLR;
        else if (LLRout[i] < -maxLLR)
            LLRout[i] = -maxLLR;
    }
}

void MOD::Demod1024QAM(complex* rSymbol, double* LLRout, complex* chGain, double scaling) {
    complex compenstd;
    double x, y, ref;
    compenstd = rSymbol[0] * chGain[0].conj();
    ref = chGain[0] * chGain[0].conj() * 1. / sqrt(682.); // Normalization factor for 1024QAM
    x = compenstd.re;
    y = compenstd.im;

    // Bit LLRs associated with real axis (bits 0, 2, 4, 6, 8)

    if (x < -30. * ref) {//1
        LLRout[0] = (16. * x + 240. * ref) * scaling;
        LLRout[2] = (8. * x + 184. * ref) * scaling;
        LLRout[4] = (4. * x + 108. * ref) * scaling;
        LLRout[6] = (2. * x + 58. * ref) * scaling;
        LLRout[8] = (1. * x + 30. * ref) * scaling;
    }
    else if (x < -28. * ref) {//2
        LLRout[0] = (15. * x + 210. * ref) * scaling;
        LLRout[2] = (7. * x + 154. * ref) * scaling;
        LLRout[4] = (3. * x + 78. * ref) * scaling;
        LLRout[6] = (1. * x + 28. * ref) * scaling;
        LLRout[8] = (1. * x + 30. * ref) * scaling;
    }
    else if (x < -26. * ref) {//3
        LLRout[0] = (14. * x + 182. * ref) * scaling;
        LLRout[2] = (6. * x + 126. * ref) * scaling;
        LLRout[4] = (2. * x + 50. * ref) * scaling;
        LLRout[6] = (1. * x + 28. * ref) * scaling;
        LLRout[8] = -(1. * x + 26. * ref) * scaling;
    }
    else if (x < -24. * ref) {//4
        LLRout[0] = (13. * x + 156. * ref) * scaling;
        LLRout[2] = (5. * x + 100. * ref) * scaling;
        LLRout[4] = (1. * x + 24. * ref) * scaling;
        LLRout[6] = (2. * x + 54. * ref) * scaling;
        LLRout[8] = -(1. * x + 26. * ref) * scaling;
    }
    else if (x < -22. * ref) {//5
        LLRout[0] = (12. * x + 132. * ref) * scaling;
        LLRout[2] = (4. * x + 76. * ref) * scaling;
        LLRout[4] = (1. * x + 24. * ref) * scaling;
        LLRout[6] = -(2. * x + 42. * ref) * scaling;
        LLRout[8] = (1. * x + 22. * ref) * scaling;
    }
    else if (x < -20. * ref) {//6
        LLRout[0] = (11. * x + 110. * ref) * scaling;
        LLRout[2] = (3. * x + 54. * ref) * scaling;
        LLRout[4] = (2. * x + 46. * ref) * scaling;
        LLRout[6] = -(1. * x + 20. * ref) * scaling;
        LLRout[8] = (1. * x + 22. * ref) * scaling;
    }
    else if (x < -18. * ref) {//7
        LLRout[0] = (10. * x + 90. * ref) * scaling;
        LLRout[2] = (2. * x + 34. * ref) * scaling;
        LLRout[4] = (3. * x + 66. * ref) * scaling;
        LLRout[6] = -(1. * x + 20. * ref) * scaling;
        LLRout[8] = -(1. * x + 18. * ref) * scaling;
    }
    else if (x < -16. * ref) {//8
        LLRout[0] = (9. * x + 72. * ref) * scaling;
        LLRout[2] = (1. * x + 16. * ref) * scaling;
        LLRout[4] = (4. * x + 84. * ref) * scaling;
        LLRout[6] = -(2. * x + 38. * ref) * scaling;
        LLRout[8] = -(1. * x + 18. * ref) * scaling;
    }
    else if (x < -14. * ref) {//9
        LLRout[0] = (8. * x + 56. * ref) * scaling;
        LLRout[2] = (1. * x + 16. * ref) * scaling;
        LLRout[4] = -(4. * x + 44. * ref) * scaling;
        LLRout[6] = (2. * x + 26. * ref) * scaling;
        LLRout[8] = (1. * x + 14. * ref) * scaling;
    }
    else if (x < -12. * ref) {//10
        LLRout[0] = (7. * x + 42. * ref) * scaling;
        LLRout[2] = (2. * x + 30. * ref) * scaling;
        LLRout[4] = -(3. * x + 30. * ref) * scaling;
        LLRout[6] = (1. * x + 12. * ref) * scaling;
        LLRout[8] = (1. * x + 14. * ref) * scaling;
    }
    else if (x < -10. * ref) {//11
        LLRout[0] = (6. * x + 30. * ref) * scaling;
        LLRout[2] = (3. * x + 42. * ref) * scaling;
        LLRout[4] = -(2. * x + 18. * ref) * scaling;
        LLRout[6] = (1. * x + 12. * ref) * scaling;
        LLRout[8] = -(1. * x + 10. * ref) * scaling;
    }
    else if (x < -8. * ref) {//12
        LLRout[0] = (5. * x + 20. * ref) * scaling;
        LLRout[2] = (4. * x + 52. * ref) * scaling;
        LLRout[4] = -(1. * x + 8. * ref) * scaling;
        LLRout[6] = (2. * x + 22. * ref) * scaling;
        LLRout[8] = -(1. * x + 10. * ref) * scaling;
    }
    else if (x < -6. * ref) {//13
        LLRout[0] = (4. * x + 12. * ref) * scaling;
        LLRout[2] = (5. * x + 60. * ref) * scaling;
        LLRout[4] = -(1. * x + 8. * ref) * scaling;
        LLRout[6] = -(2. * x + 10. * ref) * scaling;
        LLRout[8] = (1. * x + 6. * ref) * scaling;
    }
    else if (x < -4. * ref) {//14
        LLRout[0] = (3. * x + 6. * ref) * scaling;
        LLRout[2] = (6. * x + 66. * ref) * scaling;
        LLRout[4] = -(2. * x + 14. * ref) * scaling;
        LLRout[6] = -(1. * x + 4. * ref) * scaling;
        LLRout[8] = (1. * x + 6. * ref) * scaling;
    }
    else if (x < -2. * ref) {//15
        LLRout[0] = (2. * x + 2. * ref) * scaling;
        LLRout[2] = (7. * x + 70. * ref) * scaling;
        LLRout[4] = -(3. * x + 18. * ref) * scaling;
        LLRout[6] = -(1. * x + 4. * ref) * scaling;
        LLRout[8] = -(1. * x + 2. * ref) * scaling;
    }
    else if (x < 0. * ref) {//16
        LLRout[0] = x * scaling;
        LLRout[2] = (8. * x + 72. * ref) * scaling;
        LLRout[4] = -(4. * x + 20. * ref) * scaling;
        LLRout[6] = -(2. * x + 6. * ref) * scaling;
        LLRout[8] = -(1. * x + 2. * ref) * scaling;
    }
    else if (x < 2. * ref) {//17
        LLRout[0] = x * scaling;
        LLRout[2] = -(8. * x - 72. * ref) * scaling;
        LLRout[4] = (4. * x - 20. * ref) * scaling;
        LLRout[6] = (2. * x - 6. * ref) * scaling;
        LLRout[8] = (1. * x - 2. * ref) * scaling;
    }
    else if (x < 4. * ref) {//18
        LLRout[0] = (2. * x - 2. * ref) * scaling;
        LLRout[2] = -(7. * x - 70. * ref) * scaling;
        LLRout[4] = (3. * x - 18. * ref) * scaling;
        LLRout[6] = (1. * x - 4. * ref) * scaling;
        LLRout[8] = (1. * x - 2. * ref) * scaling;
    }
    else if (x < 6. * ref) {//19
        LLRout[0] = (3. * x - 6. * ref) * scaling;
        LLRout[2] = -(6. * x - 66. * ref) * scaling;
        LLRout[4] = (2. * x - 14. * ref) * scaling;
        LLRout[6] = (1. * x - 4. * ref) * scaling;
        LLRout[8] = -(1. * x - 6. * ref) * scaling;
    }
    else if (x < 8. * ref) {//20
        LLRout[0] = (4. * x - 12. * ref) * scaling;
        LLRout[2] = -(5. * x - 60. * ref) * scaling;
        LLRout[4] = (1. * x - 8. * ref) * scaling;
        LLRout[6] = (2. * x - 10. * ref) * scaling;
        LLRout[8] = -(1. * x - 6. * ref) * scaling;
    }
    else if (x < 10. * ref) {//21
        LLRout[0] = (5. * x - 20. * ref) * scaling;
        LLRout[2] = -(4. * x - 52. * ref) * scaling;
        LLRout[4] = (1. * x - 8. * ref) * scaling;
        LLRout[6] = -(2. * x - 22. * ref) * scaling;
        LLRout[8] = (1. * x - 10. * ref) * scaling;
    }
    else if (x < 12. * ref) {//22
        LLRout[0] = (6. * x - 30. * ref) * scaling;
        LLRout[2] = -(3. * x - 42. * ref) * scaling;
        LLRout[4] = (2. * x - 18. * ref) * scaling;
        LLRout[6] = -(1. * x - 12. * ref) * scaling;
        LLRout[8] = (1. * x - 10. * ref) * scaling;
    }
    else if (x < 14. * ref) {//23
        LLRout[0] = (7. * x - 42. * ref) * scaling;
        LLRout[2] = -(2. * x - 30. * ref) * scaling;
        LLRout[4] = (3. * x - 30. * ref) * scaling;
        LLRout[6] = -(1. * x - 12. * ref) * scaling;
        LLRout[8] = -(1. * x - 14. * ref) * scaling;
    }
    else if (x < 16. * ref) {//24
        LLRout[0] = (8. * x - 56. * ref) * scaling;
        LLRout[2] = -(1. * x - 16. * ref) * scaling;
        LLRout[4] = (4. * x - 44. * ref) * scaling;
        LLRout[6] = -(2. * x - 26. * ref) * scaling;
        LLRout[8] = -(1. * x - 14. * ref) * scaling;
    }
    else if (x < 18. * ref) {//25
        LLRout[0] = (9. * x - 72. * ref) * scaling;
        LLRout[2] = -(1. * x - 16. * ref) * scaling;
        LLRout[4] = -(4. * x - 84. * ref) * scaling;
        LLRout[6] = (2. * x - 38. * ref) * scaling;
        LLRout[8] = (1. * x - 18. * ref) * scaling;
    }
    else if (x < 20. * ref) {//26
        LLRout[0] = (10. * x - 90. * ref) * scaling;
        LLRout[2] = -(2. * x - 34. * ref) * scaling;
        LLRout[4] = -(3. * x - 66. * ref) * scaling;
        LLRout[6] = (1. * x - 20. * ref) * scaling;
        LLRout[8] = (1. * x - 18. * ref) * scaling;
    }
    else if (x < 22. * ref) {//27
        LLRout[0] = (11. * x - 110. * ref) * scaling;
        LLRout[2] = -(3. * x - 54. * ref) * scaling;
        LLRout[4] = -(2. * x - 46. * ref) * scaling;
        LLRout[6] = (1. * x - 20. * ref) * scaling;
        LLRout[8] = -(1. * x - 22. * ref) * scaling;
    }
    else if (x < 24. * ref) {//28
        LLRout[0] = (12. * x - 132. * ref) * scaling;
        LLRout[2] = -(4. * x - 76. * ref) * scaling;
        LLRout[4] = -(1. * x - 24. * ref) * scaling;
        LLRout[6] = (2. * x - 42. * ref) * scaling;
        LLRout[8] = -(1. * x - 22. * ref) * scaling;
    }
    else if (x < 26. * ref) {//29
        LLRout[0] = (13. * x - 156. * ref) * scaling;
        LLRout[2] = -(5. * x - 100. * ref) * scaling;
        LLRout[4] = -(1. * x - 24. * ref) * scaling;
        LLRout[6] = -(2. * x - 54. * ref) * scaling;
        LLRout[8] = (1. * x - 26. * ref) * scaling;
    }
    else if (x < 28. * ref) {//30
        LLRout[0] = (14. * x - 182. * ref) * scaling;
        LLRout[2] = -(6. * x - 126. * ref) * scaling;
        LLRout[4] = -(2. * x - 50. * ref) * scaling;
        LLRout[6] = -(1. * x - 28. * ref) * scaling;
        LLRout[8] = (1. * x - 26. * ref) * scaling;
    }
    else if (x < 30. * ref) {//31
        LLRout[0] = (15. * x - 210. * ref) * scaling;
        LLRout[2] = -(7. * x - 154. * ref) * scaling;
        LLRout[4] = -(3. * x - 78. * ref) * scaling;
        LLRout[6] = -(1. * x - 28. * ref) * scaling;
        LLRout[8] = -(1. * x - 30. * ref) * scaling;
    }
    else {//32
        LLRout[0] = (16. * x - 240. * ref) * scaling;
        LLRout[2] = -(8. * x - 184. * ref) * scaling;
        LLRout[4] = -(4. * x - 108. * ref) * scaling;
        LLRout[6] = -(2. * x - 58. * ref) * scaling;
        LLRout[8] = -(1. * x - 30. * ref) * scaling;
    }
    // Bit LLRs associated with imaginary axis (bits 1, 3, 5, 7, 9)
    if (y < -30. * ref) {//1
        LLRout[1] = (16. * y + 240. * ref) * scaling;
        LLRout[3] = (8. * y + 184. * ref) * scaling;
        LLRout[5] = (4. * y + 108. * ref) * scaling;
        LLRout[7] = (2. * y + 58. * ref) * scaling;
        LLRout[9] = (1. * y + 30. * ref) * scaling;
    }
    else if (y < -28. * ref) {//2
        LLRout[1] = (15. * y + 210. * ref) * scaling;
        LLRout[3] = (7. * y + 154. * ref) * scaling;
        LLRout[5] = (3. * y + 78. * ref) * scaling;
        LLRout[7] = (1. * y + 28. * ref) * scaling;
        LLRout[9] = (1. * y + 30. * ref) * scaling;
    }
    else if (y < -26. * ref) {//3
        LLRout[1] = (14. * y + 182. * ref) * scaling;
        LLRout[3] = (6. * y + 126. * ref) * scaling;
        LLRout[5] = (2. * y + 50. * ref) * scaling;
        LLRout[7] = (1. * y + 28. * ref) * scaling;
        LLRout[9] = -(1. * y + 26. * ref) * scaling;
    }
    else if (y < -24. * ref) {//4
        LLRout[1] = (13. * y + 156. * ref) * scaling;
        LLRout[3] = (5. * y + 100. * ref) * scaling;
        LLRout[5] = (1. * y + 24. * ref) * scaling;
        LLRout[7] = (2. * y + 54. * ref) * scaling;
        LLRout[9] = -(1. * y + 26. * ref) * scaling;
    }
    else if (y < -22. * ref) {//5
        LLRout[1] = (12. * y + 132. * ref) * scaling;
        LLRout[3] = (4. * y + 76. * ref) * scaling;
        LLRout[5] = (1. * y + 24. * ref) * scaling;
        LLRout[7] = -(2. * y + 42. * ref) * scaling;
        LLRout[9] = (1. * y + 22. * ref) * scaling;
    }
    else if (y < -20. * ref) {//6
        LLRout[1] = (11. * y + 110. * ref) * scaling;
        LLRout[3] = (3. * y + 54. * ref) * scaling;
        LLRout[5] = (2. * y + 46. * ref) * scaling;
        LLRout[7] = -(1. * y + 20. * ref) * scaling;
        LLRout[9] = (1. * y + 22. * ref) * scaling;
    }
    else if (y < -18. * ref) {//7
        LLRout[1] = (10. * y + 90. * ref) * scaling;
        LLRout[3] = (2. * y + 34. * ref) * scaling;
        LLRout[5] = (3. * y + 66. * ref) * scaling;
        LLRout[7] = -(1. * y + 20. * ref) * scaling;
        LLRout[9] = -(1. * y + 18. * ref) * scaling;
    }
    else if (y < -16. * ref) {//8
        LLRout[1] = (9. * y + 72. * ref) * scaling;
        LLRout[3] = (1. * y + 16. * ref) * scaling;
        LLRout[5] = (4. * y + 84. * ref) * scaling;
        LLRout[7] = -(2. * y + 38. * ref) * scaling;
        LLRout[9] = -(1. * y + 18. * ref) * scaling;
    }
    else if (y < -14. * ref) {//9
        LLRout[1] = (8. * y + 56. * ref) * scaling;
        LLRout[3] = (1. * y + 16. * ref) * scaling;
        LLRout[5] = -(4. * y + 44. * ref) * scaling;
        LLRout[7] = (2. * y + 26. * ref) * scaling;
        LLRout[9] = (1. * y + 14. * ref) * scaling;
    }
    else if (y < -12. * ref) {//10
        LLRout[1] = (7. * y + 42. * ref) * scaling;
        LLRout[3] = (2. * y + 30. * ref) * scaling;
        LLRout[5] = -(3. * y + 30. * ref) * scaling;
        LLRout[7] = (1. * y + 12. * ref) * scaling;
        LLRout[9] = (1. * y + 14. * ref) * scaling;
    }
    else if (y < -10. * ref) {//11
        LLRout[1] = (6. * y + 30. * ref) * scaling;
        LLRout[3] = (3. * y + 42. * ref) * scaling;
        LLRout[5] = -(2. * y + 18. * ref) * scaling;
        LLRout[7] = (1. * y + 12. * ref) * scaling;
        LLRout[9] = -(1. * y + 10. * ref) * scaling;
    }
    else if (y < -8. * ref) {//12
        LLRout[1] = (5. * y + 20. * ref) * scaling;
        LLRout[3] = (4. * y + 52. * ref) * scaling;
        LLRout[5] = -(1. * y + 8. * ref) * scaling;
        LLRout[7] = (2. * y + 22. * ref) * scaling;
        LLRout[9] = -(1. * y + 10. * ref) * scaling;
    }
    else if (y < -6. * ref) {//13
        LLRout[1] = (4. * y + 12. * ref) * scaling;
        LLRout[3] = (5. * y + 60. * ref) * scaling;
        LLRout[5] = -(1. * y + 8. * ref) * scaling;
        LLRout[7] = -(2. * y + 10. * ref) * scaling;
        LLRout[9] = (1. * y + 6. * ref) * scaling;
    }
    else if (y < -4. * ref) {//14
        LLRout[1] = (3. * y + 6. * ref) * scaling;
        LLRout[3] = (6. * y + 66. * ref) * scaling;
        LLRout[5] = -(2. * y + 14. * ref) * scaling;
        LLRout[7] = -(1. * y + 4. * ref) * scaling;
        LLRout[9] = (1. * y + 6. * ref) * scaling;
    }
    else if (y < -2. * ref) {//15
        LLRout[1] = (2. * y + 2. * ref) * scaling;
        LLRout[3] = (7. * y + 70. * ref) * scaling;
        LLRout[5] = -(3. * y + 18. * ref) * scaling;
        LLRout[7] = -(1. * y + 4. * ref) * scaling;
        LLRout[9] = -(1. * y + 2. * ref) * scaling;
    }
    else if (y < 0. * ref) {//16
        LLRout[1] = y * scaling;
        LLRout[3] = (8. * y + 72. * ref) * scaling;
        LLRout[5] = -(4. * y + 20. * ref) * scaling;
        LLRout[7] = -(2. * y + 6. * ref) * scaling;
        LLRout[9] = -(1. * y + 2. * ref) * scaling;
    }
    else if (y < 2. * ref) {//17
        LLRout[1] = y * scaling;
        LLRout[3] = -(8. * y - 72. * ref) * scaling;
        LLRout[5] = (4. * y - 20. * ref) * scaling;
        LLRout[7] = (2. * y - 6. * ref) * scaling;
        LLRout[9] = (1. * y - 2. * ref) * scaling;
    }
    else if (y < 4. * ref) {//18
        LLRout[1] = (2. * y - 2. * ref) * scaling;
        LLRout[3] = -(7. * y - 70. * ref) * scaling;
        LLRout[5] = (3. * y - 18. * ref) * scaling;
        LLRout[7] = (1. * y - 4. * ref) * scaling;
        LLRout[9] = (1. * y - 2. * ref) * scaling;
    }
    else if (y < 6. * ref) {//19
        LLRout[1] = (3. * y - 6. * ref) * scaling;
        LLRout[3] = -(6. * y - 66. * ref) * scaling;
        LLRout[5] = (2. * y - 14. * ref) * scaling;
        LLRout[7] = (1. * y - 4. * ref) * scaling;
        LLRout[9] = -(1. * y - 6. * ref) * scaling;
    }
    else if (y < 8. * ref) {//20
        LLRout[1] = (4. * y - 12. * ref) * scaling;
        LLRout[3] = -(5. * y - 60. * ref) * scaling;
        LLRout[5] = (1. * y - 8. * ref) * scaling;
        LLRout[7] = (2. * y - 10. * ref) * scaling;
        LLRout[9] = -(1. * y - 6. * ref) * scaling;
    }
    else if (y < 10. * ref) {//21
        LLRout[1] = (5. * y - 20. * ref) * scaling;
        LLRout[3] = -(4. * y - 52. * ref) * scaling;
        LLRout[5] = (1. * y - 8. * ref) * scaling;
        LLRout[7] = -(2. * y - 22. * ref) * scaling;
        LLRout[9] = (1. * y - 10. * ref) * scaling;
    }
    else if (y < 12. * ref) {//22
        LLRout[1] = (6. * y - 30. * ref) * scaling;
        LLRout[3] = -(3. * y - 42. * ref) * scaling;
        LLRout[5] = (2. * y - 18. * ref) * scaling;
        LLRout[7] = -(1. * y - 12. * ref) * scaling;
        LLRout[9] = (1. * y - 10. * ref) * scaling;
    }
    else if (y < 14. * ref) {//23
        LLRout[1] = (7. * y - 42. * ref) * scaling;
        LLRout[3] = -(2. * y - 30. * ref) * scaling;
        LLRout[5] = (3. * y - 30. * ref) * scaling;
        LLRout[7] = -(1. * y - 12. * ref) * scaling;
        LLRout[9] = -(1. * y - 14. * ref) * scaling;
    }
    else if (y < 16. * ref) {//24
        LLRout[1] = (8. * y - 56. * ref) * scaling;
        LLRout[3] = -(1. * y - 16. * ref) * scaling;
        LLRout[5] = (4. * y - 44. * ref) * scaling;
        LLRout[7] = -(2. * y - 26. * ref) * scaling;
        LLRout[9] = -(1. * y - 14. * ref) * scaling;
    }
    else if (y < 18. * ref) {//25
        LLRout[1] = (9. * y - 72. * ref) * scaling;
        LLRout[3] = -(1. * y - 16. * ref) * scaling;
        LLRout[5] = -(4. * y - 84. * ref) * scaling;
        LLRout[7] = (2. * y - 38. * ref) * scaling;
        LLRout[9] = (1. * y - 18. * ref) * scaling;
    }
    else if (y < 20. * ref) {//26
        LLRout[1] = (10. * y - 90. * ref) * scaling;
        LLRout[3] = -(2. * y - 34. * ref) * scaling;
        LLRout[5] = -(3. * y - 66. * ref) * scaling;
        LLRout[7] = (1. * y - 20. * ref) * scaling;
        LLRout[9] = (1. * y - 18. * ref) * scaling;
    }
    else if (y < 22. * ref) {//27
        LLRout[1] = (11. * y - 110. * ref) * scaling;
        LLRout[3] = -(3. * y - 54. * ref) * scaling;
        LLRout[5] = -(2. * y - 46. * ref) * scaling;
        LLRout[7] = (1. * y - 20. * ref) * scaling;
        LLRout[9] = -(1. * y - 22. * ref) * scaling;
    }
    else if (y < 24. * ref) {//28
        LLRout[1] = (12. * y - 132. * ref) * scaling;
        LLRout[3] = -(4. * y - 76. * ref) * scaling;
        LLRout[5] = -(1. * y - 24. * ref) * scaling;
        LLRout[7] = (2. * y - 42. * ref) * scaling;
        LLRout[9] = -(1. * y - 22. * ref) * scaling;
    }
    else if (y < 26. * ref) {//29
        LLRout[1] = (13. * y - 156. * ref) * scaling;
        LLRout[3] = -(5. * y - 100. * ref) * scaling;
        LLRout[5] = -(1. * y - 24. * ref) * scaling;
        LLRout[7] = -(2. * y - 54. * ref) * scaling;
        LLRout[9] = (1. * y - 26. * ref) * scaling;
    }
    else if (y < 28. * ref) {//30
        LLRout[1] = (14. * y - 182. * ref) * scaling;
        LLRout[3] = -(6. * y - 126. * ref) * scaling;
        LLRout[5] = -(2. * y - 50. * ref) * scaling;
        LLRout[7] = -(1. * y - 28. * ref) * scaling;
        LLRout[9] = (1. * y - 26. * ref) * scaling;
    }
    else if (y < 30. * ref) {//31
        LLRout[1] = (15. * y - 210. * ref) * scaling;
        LLRout[3] = -(7. * y - 154. * ref) * scaling;
        LLRout[5] = -(3. * y - 78. * ref) * scaling;
        LLRout[7] = -(1. * y - 28. * ref) * scaling;
        LLRout[9] = -(1. * y - 30. * ref) * scaling;
    }
    else {//32
        LLRout[1] = (16. * y - 240. * ref) * scaling;
        LLRout[3] = -(8. * y - 184. * ref) * scaling;
        LLRout[5] = -(4. * y - 108. * ref) * scaling;
        LLRout[7] = -(2. * y - 58. * ref) * scaling;
        LLRout[9] = -(1. * y - 30. * ref) * scaling;
    }
    // Clip LLRs to avoid overflow
    for (int i = 0; i < 10; i++) {
        if (LLRout[i] > maxLLR)
            LLRout[i] = maxLLR;
        else if (LLRout[i] < -maxLLR)
            LLRout[i] = -maxLLR;
    }
}
