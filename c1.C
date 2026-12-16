#ifdef __CLING__
#pragma cling optimize(0)
#endif
void c1()
{
//=========Macro generated from canvas: c1/c1
//=========  (Wed Dec 16 13:06:15 2026) by ROOT version 6.40.06
   TCanvas *c1 = new TCanvas("c1", "c1", 10, 47, 700, 502);
   gStyle->SetOptFit(0);
   gStyle->SetOptStat(1111);
   gStyle->SetOptTitle(1);
   TColor::SetPalette(57, nullptr);
   c1->Range(-0.8875001,-0.6875001,7.9875,6.1875);
   c1->SetFillColor(0);
   c1->SetFillStyle(1001);
   c1->SetBorderMode(0);
   c1->SetBorderSize(2);
   
   std::vector<Double_t> gre_fx_vect0{ 1, 2.1, 3.995021496602684, 6 };
   std::vector<Double_t> gre_fy_vect1{ 1, 2, 2.995535717944481, 4 };
   std::vector<Double_t> gre_fex_vect2{ 0.5, 0.5, 0.5, 0.5 };
   std::vector<Double_t> gre_fey_vect3{ 1, 2, 2, 1 };
   TGraphErrors *gre = new TGraphErrors(4, gre_fx_vect0.data(), gre_fy_vect1.data(), gre_fex_vect2.data(), gre_fey_vect3.data());
   gre->SetName("");
   gre->SetTitle("");
   gre->SetMarkerStyle(20);
   
   TH1F *Graph_histogram1 = new TH1F("Graph_histogram1", "", 100, 0, 7.1);
   Graph_histogram1->SetMinimum(0);
   Graph_histogram1->SetMaximum(5.5);
   Graph_histogram1->SetDirectory(nullptr);
   Graph_histogram1->SetStats(0);
   Graph_histogram1->SetFillColor(0);
   Graph_histogram1->SetFillStyle(1001);
   Graph_histogram1->GetXaxis()->SetLabelFont(42);
   Graph_histogram1->GetXaxis()->SetTitleOffset(1);
   Graph_histogram1->GetXaxis()->SetTitleFont(42);
   Graph_histogram1->GetYaxis()->SetLabelFont(42);
   Graph_histogram1->GetYaxis()->SetTitleFont(42);
   Graph_histogram1->GetZaxis()->SetLabelFont(42);
   Graph_histogram1->GetZaxis()->SetTitleOffset(1);
   Graph_histogram1->GetZaxis()->SetTitleFont(42);
   gre->SetHistogram(Graph_histogram1);
   
   gre->Draw("alp");
   c1->Modified();
   c1->SetSelected(c1);
}
