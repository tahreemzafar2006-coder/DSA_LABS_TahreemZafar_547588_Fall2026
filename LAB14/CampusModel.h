// CampusModel.h
// Network model for the NUST campus fibre extension.
//
// *** ALL LENGTHS AND UNIT COSTS BELOW ARE ESTIMATES, NOT MEASUREMENTS. ***
// Lengths are rough walking-distance guesses from a campus sketch. Unit costs
// are assumed planning figures. Change them here; nothing else needs editing.
//
// Each candidate link between two buildings may have up to two options:
//   DUCT   : pull new fibre through an existing duct. Longer route, but no digging.
//   TRENCH : dig a new trench along a shorter route, sometimes crossing roads.
// Building both options for one pair would be pointless, so each pair becomes a
// single graph edge whose weight is the cheaper option. The chosen option is
// recorded so it can be reported.
//
// Edge weight = one-off capital cost in PKR:
//   DUCT   : L_duct   * (cable + ductPull * ductMult) + termination
//   TRENCH : L_trench * (cable + trench   * digMult)  + crossings * roadCrossing * digMult + termination
// Included    : cable, labour, excavation and reinstatement, road crossings, splicing.
// Left out    : maintenance, outage risk, disruption to traffic, future capacity,
//               redundancy (an MST has no backup path), approval time.
// The termination cost is the same on every link. Every spanning tree has
// exactly V-1 links, so it shifts every tree's total equally and cannot change
// which tree is cheapest.
#pragma once
#include <string>
#include <vector>
#include <cstdio>
#include "Graph.h"

struct CostParams {
    double cablePerM;       // PKR/m, armoured single-mode cable supplied and laid
    double ductPullPerM;    // PKR/m, rodding/cleaning old duct and pulling cable
    double trenchPerM;      // PKR/m, excavation, new HDPE duct, backfill, reinstatement
    double roadCrossing;    // PKR per road crossing (cutting, reinstatement, traffic control)
    double termination;     // PKR per link (splicing, patch panels at both ends)
    double digMult;         // sensitivity knob: scales all excavation costs
    double ductMult;        // sensitivity knob: scales duct pulling costs (duct condition)

    static CostParams baseline() {
        CostParams p;
        p.cablePerM = 350; p.ductPullPerM = 600; p.trenchPerM = 1100;
        p.roadCrossing = 300000; p.termination = 80000;
        p.digMult = 1.0; p.ductMult = 1.0;
        return p;
    }
};

struct CandidateLink {
    int a, b;
    int ductLen;      // metres, 0 = no existing duct on this pair
    int trenchLen;    // metres, 0 = trench not feasible (building, protected area)
    int crossings;    // road crossings on the trench route
};

enum LinkOption { OPT_DUCT = 0, OPT_TRENCH = 1 };

struct LinkChoice {
    int a, b;
    LinkOption option;
    long long ductCost, trenchCost;   // -1 if that option is unavailable
};

class CampusModel {
public:
    CampusModel() {
        const char* names[] = {
            "DataCentre", "SEECS", "NBS", "SMME", "SCME", "Library",
            "Admin", "SADA", "NICE", "Hostels", "Medical"
        };
        for (int i = 0; i < 11; ++i) buildings_.push_back(names[i]);

        // a, b, ductLen, trenchLen, crossings   (ESTIMATES)
        const CandidateLink links[] = {
            { 0, 1,  150,  90, 0 },   // DataCentre - SEECS
            { 0, 5,  600, 280, 1 },   // DataCentre - Library
            { 1, 2,  820, 330, 1 },   // SEECS - NBS
            { 1, 3,    0, 420, 1 },   // SEECS - SMME     (no duct)
            { 1, 5,  340,   0, 0 },   // SEECS - Library  (duct only)
            { 1, 4,    0, 500, 2 },   // SEECS - SCME     (no duct)
            { 5, 6,  260, 210, 0 },   // Library - Admin
            { 5, 2,  450,   0, 0 },   // Library - NBS    (duct only)
            { 5, 7,  760, 340, 1 },   // Library - SADA
            { 6, 2,  400, 240, 1 },   // Admin - NBS
            { 6, 4,  680, 310, 1 },   // Admin - SCME
            { 6,10,  380, 220, 1 },   // Admin - Medical
            { 3, 4,  320, 230, 0 },   // SMME - SCME
            { 3, 8,    0, 380, 1 },   // SMME - NICE      (no duct)
            { 4, 8,  620, 270, 1 },   // SCME - NICE
            { 4, 9, 1100, 430, 1 },   // SCME - Hostels
            { 2, 7,  520,   0, 0 },   // NBS - SADA       (duct only)
            { 7, 9,  560, 290, 1 },   // SADA - Hostels
            { 8, 9,    0, 480, 2 },   // NICE - Hostels   (no duct)
            {10, 9,  450,   0, 0 },   // Medical - Hostels (duct only)
        };
        for (size_t i = 0; i < sizeof(links) / sizeof(links[0]); ++i) links_.push_back(links[i]);
    }

    int numBuildings() const { return (int)buildings_.size(); }
    const std::string& name(int i) const { return buildings_[i]; }
    const std::vector<CandidateLink>& links() const { return links_; }

    // Builds the weighted graph for the given cost assumptions.
    // disabledDuct / disabledTrench: optional pair index whose option is removed
    // (used for the "what if this duct is blocked?" scenarios).
    std::vector<Edge> buildEdges(const CostParams& p, std::vector<LinkChoice>* choices = 0,
                                 int disabledDuct = -1, int disabledTrench = -1) const {
        std::vector<Edge> edges;
        if (choices) choices->clear();
        for (size_t i = 0; i < links_.size(); ++i) {
            const CandidateLink& L = links_[i];
            long long dc = -1, tc = -1;
            if (L.ductLen > 0 && (int)i != disabledDuct)
                dc = (long long)(L.ductLen * (p.cablePerM + p.ductPullPerM * p.ductMult) + p.termination + 0.5);
            if (L.trenchLen > 0 && (int)i != disabledTrench)
                tc = (long long)(L.trenchLen * (p.cablePerM + p.trenchPerM * p.digMult)
                                 + L.crossings * p.roadCrossing * p.digMult + p.termination + 0.5);
            if (dc < 0 && tc < 0) continue;
            LinkOption opt = (tc < 0 || (dc >= 0 && dc <= tc)) ? OPT_DUCT : OPT_TRENCH;
            edges.push_back(Edge(L.a, L.b, (Weight)(opt == OPT_DUCT ? dc : tc)));
            if (choices) {
                LinkChoice c = { L.a, L.b, opt, dc, tc };
                choices->push_back(c);
            }
        }
        return edges;
    }

    // Returns the LinkChoice for pair (u,v), or 0.
    static const LinkChoice* findChoice(const std::vector<LinkChoice>& choices, int u, int v) {
        for (size_t i = 0; i < choices.size(); ++i)
            if ((choices[i].a == u && choices[i].b == v) || (choices[i].a == v && choices[i].b == u))
                return &choices[i];
        return 0;
    }

    void printCandidates(const CostParams& p) const {
        std::vector<LinkChoice> ch;
        buildEdges(p, &ch);
        std::printf("  %-24s %8s %8s %4s %14s %14s  %s\n",
                    "Link", "Duct m", "Trench m", "Rd", "Duct PKR", "Trench PKR", "Cheaper");
        for (size_t i = 0; i < links_.size(); ++i) {
            const CandidateLink& L = links_[i];
            const LinkChoice* c = findChoice(ch, L.a, L.b);
            std::string label = buildings_[L.a] + " - " + buildings_[L.b];
            std::printf("  %-24s %8s %8s %4d %14s %14s  %s\n", label.c_str(),
                        L.ductLen ? std::to_string(L.ductLen).c_str() : "-",
                        L.trenchLen ? std::to_string(L.trenchLen).c_str() : "-",
                        L.crossings,
                        c->ductCost >= 0 ? std::to_string(c->ductCost).c_str() : "-",
                        c->trenchCost >= 0 ? std::to_string(c->trenchCost).c_str() : "-",
                        c->option == OPT_DUCT ? "duct" : "trench");
        }
    }

private:
    std::vector<std::string> buildings_;
    std::vector<CandidateLink> links_;
};
