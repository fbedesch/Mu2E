#include "classes/Mu2Edata.h"
#include "classes/LaserConf.h"
#include <TMath.h>
#include <TGraph.h>
#include <TH1.h>
#include <TString.h>
#include <TFile.h>
#include <iostream>

void SplitFW(TString fName)
{
    //
    // View basic features of all photodiodes in the laser system
    //
    Int_t Opt = 1;  // Assume ART format
    Mu2Edata *data = new Mu2Edata(fName, Opt);  // Access data file
    //
    // Start Laser processing
    Int_t OptLC = 0;
    LaserConf LC(data, OptLC);  // Disable means
    Int_t MinHits = 1500;
    LC.SetMinHits(MinHits);
    //
    Double_t Transm = 0.0;   // Starting transmittance
    Double_t TransmW = 0.0;   // Starting transmittance
    Double_t minDiff = 0.04;
    TString fname;
    TFile *fSplit = nullptr;
    Int_t FWnum = 0;            // First file
    fname = Form("SplitFW_%d.root",FWnum);
    fSplit = new TFile(fname,"RECREATE");
    TDirectory *calo = fSplit->mkdir("caloAnalyzer");
    calo->cd();
    //
    Double_t nEv = 0;
    Int_t minEv = 300;     // minimum number of events per point
    //
    // Main event loop
    //
    TTree *tree = data->GetTree();
    std::vector<TTree *>oTrees(15);
    oTrees[0] = tree->CloneTree(0);
    //
    Long64_t nentries = (Int_t) tree->GetEntries();
    std::cout<<"SplitFW: Nentries= "<<nentries<<std::endl;
    for (Long64_t i = 0; i <nentries; ++i) {
        tree->GetEntry(i);    // Load new entry
        Int_t Nhits = data->GetNhits();
        if(i%1000 == 0)std::cout<<"SplitFW: processing event "<<i<<std::endl;
        if(Nhits > LC.fMinHits){            // Select laser events
            Double_t meanDbef =0.0;
            Double_t meanDaft =0.0;
            Int_t NfwD = LC.GetFW_PINs(Nhits, meanDbef, meanDaft);
            if(NfwD == 2){                 // Request all filter wheel data
                Double_t evTr = meanDaft/meanDbef;
                Double_t evTr2 = evTr*evTr;
                if(nEv == 0 || TMath::Abs(Transm-evTr) > minDiff ){   // Found transition
                    if(nEv > minEv){
                        std::cout<<"Finished file "<<fname<<", #EVENTS "<<nEv<<", transmission = "<<Transm<<std::endl;
                        oTrees[FWnum]->Write();
                        fSplit->Close();
                        delete fSplit;
                        FWnum++;
                        fname  = Form("SplitFW_%d.root",FWnum);
                        fSplit = new TFile(fname,"RECREATE");
                        calo = fSplit->mkdir("caloAnalyzer");
                        calo->cd();
                        oTrees[FWnum] = tree->CloneTree(0);
                    }
                    Transm = evTr;
                    oTrees[FWnum]->Fill();
                    nEv = 1.0;
                } else {
                    Transm = evTr/(nEv+1.)+(nEv/(nEv+1.))*Transm;
                    oTrees[FWnum]->Fill();
                    nEv++;
                }
            }
        } // end if on Nhits
    } // end loop on entries
    //
    if(nEv > minEv){
        std::cout<<"Finished file "<<fname<<", #EVENTS "<<nEv<<", transmission = "<<Transm<<std::endl;
        oTrees[FWnum]->Write();
        fSplit->Close();
    }
    //

}
