
#include "classes/LaserConf.h"

void LaserView(TString fName, Int_t MinHits = 2650, Bool_t Prt = kFALSE)
{
    //
    // View basic features of all photodiodes in the laser system
    //
    Int_t Opt = 1;  // Assume ART format
    Mu2Edata *data = new Mu2Edata(fName, Opt);  // Access data file
    //
    // Start Laser processing
    LaserConf LC(data);
    LC.SetMinHits(MinHits);
    //
    LC.FillPINhist();
    std::cout<<"LaserView: Histograms filled"<<std::endl;
    //
    LC.PrintPINhist(Prt);

}
