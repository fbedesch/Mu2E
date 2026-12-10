//
#ifndef G__LASERCONF_H
#define G__LASERCONF_H
//
// ROOT
#include <TString.h>
#include <TFile.h>
#include <TMath.h>
#include <TVectorD.h>
#include <TCanvas.h>
#include <TH1.h>
#include <TH2.h>
//
// STD
#include <iostream>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>
//
// Local
#include "code/classes/Mu2Edata.h"
//
//
//
class LaserConf
{
        //
        // Class to display state of pin diodes of laser system
        //
private:
        //
        // Inputs
        TString fName;  // Input data file
        Int_t fOpt;     // Input data file type (0= binary, 1= ART)
        Mu2Edata *fdata;
        //
        // Configuration data
        // Identification of pin diodes
        // Disk and phi = -2 for diodes on the optical table before the FW
        // Sphere   FW0 and pin selection 0/1      (FW00, FW01)
        // Disk and phi = -1 for diodes on the optical table after  the FW
        // Sphere   FW1 and pin selection 0/1      (FW10, FW11)
        static const Int_t fNdiode   = 20;    // Number of pin diodes in whole system
        static const Int_t fNsphere  = 10;    // Number of spheres in whole system
        static const Int_t fNdtc     = 24;    // Number of DTC
        static const Int_t fNboard  = 161;      // Number of boards
        static const Int_t fNchann  = 20;       // Number of Channels/board
        //
        Int_t fBoardToDTC[fNboard];             // DTC containing given board
        // Disk on Nth diode
        Int_t fDisk[fNdiode] = {-2, -2, -1, -1,                 // Optical Board
                                 0, 0, 0, 0, 0, 0, 0, 0,        // Disk 0
                                 1, 1, 1, 1, 1, 1, 1, 1};       // Disk 1
        // Phi of Nth diode
        Int_t fPhi[fNdiode]  = {-2, -2, -1, -1,
                                 0, 0, 0, 0, 1, 1, 1, 1,
                                 0, 0 ,0, 0, 1, 1, 1, 1};
        // Board of Nth diode
        Int_t fBoard[fNdiode]= {160, 160, 160, 160,
                                  9, 10,  8, 11, 51, 48, 50, 49,
                                 89, 90, 88, 91,129,128,130,131} ;
        // Channel of Nth diode
        Int_t fChann[fNdiode]= { 18, 19, 16, 17,                // was 4,5,16,17 until morning 21/7/2026
                                 19, 19, 19, 19,  0,  0,  0,  0,
                                 19, 19, 19, 19,  0,  0,  0,  0};
        // Sphere of Nth diode (S or L)
        TString fSphere[fNdiode] = {"FW0", "FW0", "FW1", "FW1",
                                    "S", "S", "L", "L", "S", "S", "L", "L",
                                    "S", "S", "L", "L", "S", "S", "L", "L"};
        // SPhere top of bottom (TOP or BOT)
        TString fTopBot[fNdiode] = {"FW00", "FW01", "FW10", "FW11",
                                    "TOP", "BOT", "TOP", "BOT", "TOP", "BOT", "TOP", "BOT",
                                    "TOP", "BOT", "TOP", "BOT", "TOP", "BOT", "TOP", "BOT"};
        //
        // Channel descriptions
        //
        TString fDescr[fNdiode];
        //
        // Bundles
        //
        void ReadBundle(TString InFile);        // Readin bundle configuration from map
        void GetMeans();                        // Scans file to get mean&sigma of every channel
        Int_t fBoardChToBundle  [fNboard][fNchann];     // Bundle number associated to board/channel
        Double_t fBoardChToMean [fNboard][fNchann];     // Peak mean  associated to board/channel
        Double_t fBoardChToSigma[fNboard][fNchann];     // Peak sigma associated to board/channel
        Double_t fBoardChToMeanC [fNboard][fNchann];     // Peak mean  associated to board/channel (corrected)
        Double_t fBoardChToSigmaC[fNboard][fNchann];     // Peak sigma associated to board/channel (corrected)
        Double_t fBoardChToNum  [fNboard][fNchann];     // Nr. of events associated to board/channel
        Double_t fBoardChToNumC [fNboard][fNchann];     // Nr. of events associated to board/channel with correction
        Double_t fRefMean;                              // Mean of diodes 0 and 1 (on table before FW)
        static const Int_t fNbundle  = 16;      // Number of bundles
        Int_t fBundleToPIN1[fNbundle] = {4, 4, 6, 6, 8, 8, 10, 10, 12, 12, 14, 14, 16, 16, 18, 18};
        Int_t fBundleToPIN2[fNbundle] = {5, 5, 7, 7, 9, 9, 11, 11, 13, 13, 15, 15, 17, 17, 19, 19};
        //
        // Mean time differences wrt laser box
        // DTC
        Double_t fDtcTimeM[fNdtc]; // Mean
        Double_t fDtcTimeS[fNdtc]; // Sigma
        Double_t fDtcNum  [fNdtc]; // Nr of events for DCT
        // Boards
        Double_t fBoardTimeM[fNboard]; // Mean
        Double_t fBoardTimeS[fNboard]; // Sigma
        Double_t fBoardNum  [fNboard]; // Nr of events for boards
        //
        //
public:
        //
        // Constructors
        LaserConf();    // Just load configuration
        LaserConf(Mu2Edata *data, Int_t Opt = 1);  // Prepare also histograms
        void InitConf();
        // Destructor
        ~LaserConf();
        //
        //
        // Laser selection
        Int_t fMinHits;         // Minimum number of hits for laser event selection
        Int_t fnSel;            // Number of hits in time window
        //
        // Accessors
        Int_t GetNdiodes(){ return fNdiode; };  // Nr. of diodes
        Int_t GetDisk (Int_t nD){ return fDisk [nD]; }; // Disk
        Int_t GetPhi  (Int_t nD){ return fPhi  [nD]; }; // Phi
        Int_t GetBoard(Int_t nD){ return fBoard[nD]; }; // Board
        Int_t GetChann(Int_t nD){ return fChann[nD]; }; // Channel
        TString GetSphere(Int_t nD){ return fSphere[nD]; };     // Sphere
        TString GetTopBot(Int_t nD){ return fTopBot[nD]; };     // PIN selection
        TString GetDescr (Int_t nD){ return fDescr [nD]; };     // Channel description
        //
        // Some utilities
        Int_t GetDiode(Int_t nBoard, Int_t nChann);     // Return diode number from board and channel (-1 = fail)
        Bool_t isCAPHRI(Int_t nBoard, Int_t nChann);    // True if it's a LYSO crystal
        Double_t GetPINref(Int_t Nhits, Double_t &meanD, Double_t &meanT);  // Return #FW00-01 PIN and their average
        Double_t GetFW_PINs(Int_t Nhits, Double_t &meanDb, Double_t &meanDa); // Return before and after FW average
        //
        //
        // Print mean and sigma of every channel
        void PrintMeans();
        //
        // Laser correction
        // Currently NOT used
        void LaserCorrection(TH1D *hRatio, TH1D *hPeakBs, TH1D *hCorr); // Correct for laser fluctuations
        //
        // General histograms
        //
        TCanvas *fC;            // Global histograms
        TH1D *fh_nHit;          // # Hits
        TH1D *fh_nSel;          // # selected laser hits
        TH1D *fh_nSamp;         // # Samples
        TH1D *fh_nHitLevt;      // Number of hits vs. laser event number
        TH1D *fh_PevtLevt;      // Processed event number vs Laser event number
        TH1D *fh_nEvtPevt;      // Stored event number vs Processed event number
        //
        // Good boards
        TH1D *fh_B03t;          // Board 03 timing distr. 111
        TH1D *fh_B04t;          // Board 04 timing distr. 146
        TH1D *fh_B05t;          // Board 05 timing distr. 145
        TH1D *fh_B06t;          // Board 06 timing distr.  78
        // Bad boards
        TH1D *fh_B00t;          // Board 00 timing distr.
        TH1D *fh_B01t;          // Board 01 timing distr.
        TH1D *fh_B24t;          // Board 24 timing distr.
        TH1D *fh_B25t;          // Board 25 timing distr.
        TH1D *fh_B40t;          // Board 40 timing distr.
        TH1D *fh_B41t;          // Board 41 timing distr.
        TH1D *fh_B64t;          // Board 64 timing distr.
        TH1D *fh_B65t;          // Board 65 timing distr.
        //
        void SetMinHits(Int_t nh){ fMinHits = nh; };
        //
        void BookGenPlots();          // Book general histograms
        void PrintGenPlots();
        //
        // Histograms for PIN
        //
        TCanvas *fCnv[fNdiode]; // two canvanses for each sphere
        TH1D *fh_base[fNdiode]; // diode baseline distribution
        TH1D *fh_bRMS[fNdiode]; // diode baseline RMS distribution
        TH1D *fh_peak[fNdiode]; // diode peak value distribution
        TH1D *fh_peak_bs[fNdiode]; // diode peak value distribution (baseline subtracted)
        TH1D *fh_PkRatio[fNsphere]; // peak ratio of diodes in same sphere
        TH1D *fh_PkInt[fNdiode];// diode peak interpolation variable distribution
        TH1  *fh_PkCum[fNdiode];// Cumulative of the above
        TH1D *fh_PkRti[fNdiode];// Ratio of Peak value and mean of FW00/FW01
        TH1D *fh_PkCor[fNdiode];// Laser corrected peak distribution
        //
        TH2D *fh2_FW10c;         // Time evolution corrected
        TH2D *fh2_FW11c;         // Time evolution corrected
        TH2D *fh2_FW10r;         // Time evolution raw
        TH2D *fh2_FW11r;         // Time evolution raw
        //
        void BookPINplots();          // Book PIN/diode histograms
        void FillPINhist();           // Fill histograms (Opt = 0 binary files, 1 for ART)
        void PrintPINhist(Bool_t Prt = kFALSE);          // Display histograms
        //
        // Histograms for bundles
        //
        TCanvas *fCbdl[fNbundle];       // One canvas/bundle
        TH1D *fhb_num [fNbundle];       // Number of fibers found in bundle
        // Uncorrected
        TH1D *fhb_Mean[fNbundle];       // Mean of highest bin in bundle
        TH1D *fhb_Min [fNbundle];       // Smallest value in bundle
        TH1D *fhb_Max [fNbundle];       // Highest value in bundle
        // Baseline subtracted
        TH1D *fhb_Meanb[fNbundle];       // Mean of all values in bundle
        TH1D *fhb_Fibrem[fNbundle];     // Individual means
        TH1D *fh_MbRti [fNbundle];       // Ratio of Peak value mean and mean of FW00/FW01
        TH1D *fhb_Meanbc [fNbundle];        // Laser corrected peak mean distribution
        TH1D *fhb_Minb [fNbundle];       // Smallest value in bundle
        TH1D *fhb_Maxb [fNbundle];       // Highest value in bundle
        TH1D *fhb_Fibreb[fNbundle];      // All fiber values
        TH1D *fhb_Fibrebc[fNbundle];      // All fiber values corrected
        TH1D *fh_FbRti [fNbundle];        // Ratio of all fiber values and mean of FW00/FW01
        //
        void BookBundlePlots();        // Book bundle plots
        void FillBundHist();           // Fill histograms (Opt = 0 binary files, 1 for ART)
        void PrintBundHist(Bool_t Prt = kFALSE);          // Display histograms
};
#endif
