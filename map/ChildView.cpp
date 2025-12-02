// ChildView.cpp : implementation of the CChildView class
//

#include "pch.h"
#include "framework.h"
#include "map.h"            // ★ 프로젝트 이름이 map이므로 map.h
#include "ChildView.h"
#include "resource.h"        // ★ 반드시 필요 (IDB_SCHOOLMAP 인식)

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

#include <vector>
#include <queue>
#include <cmath>
#include <limits>
#include <algorithm>
#include <functional>


// ------------------------------------------------------------
// 데이터 구조
// ------------------------------------------------------------

struct Node
{
    CPoint pt;
};

struct Edge
{
    int u, v;
    double w;
    bool isShortest;
};


static std::vector<Node> g_nodes;
static std::vector<Edge> g_edges;

static int g_ctrlFirst = -1;

static int g_altStart = -1;
static int g_altEnd = -1;

static bool   g_hasShortest = false;
static double g_shortTotal = 0;


// ------------------------------------------------------------
// 유틸 함수
// ------------------------------------------------------------

int HitTestNode(CPoint pt, int radius = 10)
{
    int r2 = radius * radius;

    for (int i = 0; i < (int)g_nodes.size(); i++)
    {
        int dx = pt.x - g_nodes[i].pt.x;
        int dy = pt.y - g_nodes[i].pt.y;
        if (dx * dx + dy * dy <= r2)
            return i;
    }
    return -1;
}

void AddNode(CPoint pt)
{
    if (HitTestNode(pt) >= 0) return;
    Node n;
    n.pt = pt;
    g_nodes.push_back(n);
}

double GetDist(CPoint a, CPoint b)
{
    double dx = (double)a.x - (double)b.x;
    double dy = (double)a.y - (double)b.y;

    return std::sqrt(dx * dx + dy * dy);
}

void AddEdge(int a, int b)
{
    if (a == b) return;

    if (a > b) std::swap(a, b);

    double w = GetDist(g_nodes[a].pt, g_nodes[b].pt);

    for (auto& e : g_edges)
    {
        if (e.u == a && e.v == b)
        {
            e.w = w;
            return;
        }
    }

    Edge e;
    e.u = a;
    e.v = b;
    e.w = w;
    e.isShortest = false;

    g_edges.push_back(e);
}

void ResetShortest()
{
    for (auto& e : g_edges)
        e.isShortest = false;

    g_altStart = -1;
    g_altEnd = -1;

    g_hasShortest = false;
    g_shortTotal = 0.0;
}


// ------------------------------------------------------------
// Dijkstra (C++14 호환 버전)
// ------------------------------------------------------------

bool RunDijkstra(int start, int goal)
{
    int N = (int)g_nodes.size();
    if (N == 0) return false;

    const double INF = std::numeric_limits<double>::infinity();

    std::vector<double> dist(N, INF);
    std::vector<int>    prev(N, -1);

    std::vector<std::vector<std::pair<int, double>>> adj(N);

    for (auto& e : g_edges)
    {
        adj[e.u].push_back(std::make_pair(e.v, e.w));
        adj[e.v].push_back(std::make_pair(e.u, e.w));
    }

    typedef std::pair<double, int> P;
    std::priority_queue<P, std::vector<P>, std::greater<P>> pq;

    dist[start] = 0.0;
    pq.push(P(0.0, start));

    while (!pq.empty())
    {
        P t = pq.top();
        pq.pop();
        double d = t.first;
        int    u = t.second;

        if (d > dist[u]) continue;
        if (u == goal) break;

        for (size_t i = 0; i < adj[u].size(); i++)
        {
            int v = adj[u][i].first;
            double w = adj[u][i].second;

            if (dist[v] > dist[u] + w)
            {
                dist[v] = dist[u] + w;
                prev[v] = u;
                pq.push(P(dist[v], v));
            }
        }
    }

    if (dist[goal] == INF)
        return false;

    for (auto& e : g_edges)
        e.isShortest = false;

    std::vector<int> path;

    for (int cur = goal; cur != -1; cur = prev[cur])
        path.push_back(cur);

    std::reverse(path.begin(), path.end());

    for (int i = 0; i + 1 < (int)path.size(); i++)
    {
        int a = path[i];
        int b = path[i + 1];

        if (a > b) std::swap(a, b);

        for (auto& e : g_edges)
        {
            if (e.u == a && e.v == b)
            {
                e.isShortest = true;
                break;
            }
        }
    }

    g_hasShortest = true;
    g_shortTotal = dist[goal];

    return true;
}


// ------------------------------------------------------------
// CChildView 구현
// ------------------------------------------------------------

CChildView::CChildView()
{
    m_bitmap.LoadBitmap(IDB_SCHOOLMAP);   // ★ 이 줄에서 오류 나면 리소스 미설정
}

CChildView::~CChildView()
{
}

BEGIN_MESSAGE_MAP(CChildView, CWnd)
    ON_WM_PAINT()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONDOWN()
END_MESSAGE_MAP()

BOOL CChildView::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CWnd::PreCreateWindow(cs))
        return FALSE;

    cs.dwExStyle |= WS_EX_CLIENTEDGE;
    cs.lpszClass = AfxRegisterWndClass(
        CS_HREDRAW | CS_VREDRAW,
        ::LoadCursor(nullptr, IDC_ARROW),
        (HBRUSH)(COLOR_WINDOW + 1),
        nullptr);

    return TRUE;
}


// ------------------------------------------------------------
// 마우스 이벤트
// ------------------------------------------------------------

void CChildView::OnRButtonDown(UINT nFlags, CPoint point)
{
    AddNode(point);
    g_ctrlFirst = -1;
    Invalidate(FALSE);
    CWnd::OnRButtonDown(nFlags, point);
}

void CChildView::OnLButtonDown(UINT nFlags, CPoint point)
{
    int hit = HitTestNode(point);

    bool ctrl = (nFlags & MK_CONTROL) != 0;
    bool alt = (GetKeyState(VK_MENU) & 0x8000) != 0;

    if (hit < 0)
    {
        CWnd::OnLButtonDown(nFlags, point);
        return;
    }

    if (ctrl)                 // 파란 간선 연결
    {
        if (g_ctrlFirst < 0)
            g_ctrlFirst = hit;
        else
        {
            if (g_ctrlFirst != hit)
                AddEdge(g_ctrlFirst, hit);

            g_ctrlFirst = -1;
        }
    }
    else if (alt)            // 최단 경로
    {
        if (g_altStart < 0 || g_altEnd >= 0)
        {
            ResetShortest();
            g_altStart = hit;
        }
        else
        {
            g_altEnd = hit;
            if (g_altStart != g_altEnd)
                RunDijkstra(g_altStart, g_altEnd);
        }
    }

    Invalidate(FALSE);
    CWnd::OnLButtonDown(nFlags, point);
}


// ------------------------------------------------------------
// 그리기
// ------------------------------------------------------------

void CChildView::OnPaint()
{
    CPaintDC dc(this);

    CRect rc;
    GetClientRect(&rc);

    CDC memDC;
    memDC.CreateCompatibleDC(&dc);

    CBitmap backBmp;
    backBmp.CreateCompatibleBitmap(&dc, rc.Width(), rc.Height());
    CBitmap* oldBmp = memDC.SelectObject(&backBmp);

    memDC.FillSolidRect(rc, RGB(255, 255, 255));

    // 1) 배경 지도
    {
        CDC bmpDC;
        bmpDC.CreateCompatibleDC(&dc);

        BITMAP bm;
        m_bitmap.GetBitmap(&bm);

        CBitmap* old = bmpDC.SelectObject(&m_bitmap);

        memDC.StretchBlt(
            0, 0, rc.Width(), rc.Height(),
            &bmpDC, 0, 0, bm.bmWidth, bm.bmHeight,
            SRCCOPY);

        bmpDC.SelectObject(old);
    }

    memDC.SetBkMode(TRANSPARENT);

    // 2) 간선
    CPen blue(PS_SOLID, 2, RGB(0, 0, 255));
    CPen red(PS_SOLID, 2, RGB(255, 0, 0));

    for (auto& e : g_edges)
    {
        if (e.isShortest)
            memDC.SelectObject(&red);
        else
            memDC.SelectObject(&blue);

        CPoint a = g_nodes[e.u].pt;
        CPoint b = g_nodes[e.v].pt;

        memDC.MoveTo(a);
        memDC.LineTo(b);

        CString s;
        s.Format(_T("%.0f"), e.w);

        memDC.TextOut((a.x + b.x) / 2, (a.y + b.y) / 2, s);
    }

    // 3) 노드
    for (auto& n : g_nodes)
    {
        CRect r(n.pt.x - 5, n.pt.y - 5, n.pt.x + 5, n.pt.y + 5);
        memDC.FillSolidRect(r, RGB(255, 255, 255));
        memDC.FrameRect(r, &CBrush(RGB(0, 0, 0)));
    }

    // 4) 최단거리 표시
    if (g_hasShortest)
    {
        CString s;
        s.Format(_T("최단거리 = %.1f"), g_shortTotal);
        memDC.SetTextColor(RGB(255, 0, 0));
        memDC.TextOut(10, 10, s);
    }

    dc.BitBlt(0, 0, rc.Width(), rc.Height(), &memDC, 0, 0, SRCCOPY);
    memDC.SelectObject(oldBmp);
}
