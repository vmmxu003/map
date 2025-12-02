#pragma once

class CChildView : public CWnd
{
public:
    CChildView();
    virtual ~CChildView();

protected:
    CBitmap m_bitmap;   // 배경 지도 비트맵

protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

    afx_msg void OnPaint();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point);

    DECLARE_MESSAGE_MAP()
};
