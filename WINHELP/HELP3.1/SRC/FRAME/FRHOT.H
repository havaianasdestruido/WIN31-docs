typedef struct mhi
  {
  IFCM ifcm;
  INT ifrFirst;
  INT ifrLast;
  ULONG lHotID;
  } MHI, FAR *QMHI;

void RegisterHotspots(QDE, IFCM, INT);
void ReleaseHotspots(QDE, IFCM);
void HiliteNextHotspot(QDE, INT);
RCT RctLastHotspotHit(QDE);
INT ImhiFromLHotID(QDE, ULONG);
INT FSelectHotspot(QDE, INT);
void HitHotspot(QDE, INT);
void VerifyHotspot(QDE);
void DrawHotspot(QDE, INT);
INT FHotspotVisible(QDE, INT);
BOOL FHiliteVisibleHotspots(QDE, BOOL);
