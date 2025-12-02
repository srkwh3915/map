// ChildView.cpp : CChildView 클래스의 구현
//

#include "pch.h"
#include "framework.h"
#include "map.h"            // 프로젝트 이름 map.h
#include "ChildView.h"
#include <string>
#include <limits>
#include <algorithm>
#include <vector>

#ifdef _DEBUG
#define new DEBUG_NEW
#endif

// CChildView

CChildView::CChildView()
{
    m_sel1 = -1;
    m_sel2 = -1;
}

CChildView::~CChildView()
{
}

BEGIN_MESSAGE_MAP(CChildView, CWnd)
    ON_WM_PAINT()
    ON_WM_LBUTTONDOWN()
    ON_WM_RBUTTONDOWN() // [중요] 메시지 맵에 등록됨
    ON_WM_KEYDOWN()
END_MESSAGE_MAP()


// CChildView 메시지 처리기

BOOL CChildView::PreCreateWindow(CREATESTRUCT& cs)
{
    if (!CWnd::PreCreateWindow(cs))
        return FALSE;

    cs.dwExStyle |= WS_EX_CLIENTEDGE;
    cs.style &= ~WS_BORDER;
    cs.lpszClass = AfxRegisterWndClass(CS_HREDRAW | CS_VREDRAW | CS_DBLCLKS,
        ::LoadCursor(nullptr, IDC_ARROW), reinterpret_cast<HBRUSH>(COLOR_WINDOW + 1), nullptr);

    return TRUE;
}

// =======================
// 그리기 (OnPaint)
// =======================
void CChildView::OnPaint()
{
    CPaintDC dc(this);

    if (m_bgImage.IsNull()) {
        m_bgImage.Load(_T("map.jpg"));
    }

    if (!m_bgImage.IsNull()) {
        m_bgImage.Draw(dc.GetSafeHdc(), 0, 0);
    }

    CPen penBlue(PS_SOLID, 2, RGB(0, 0, 255));
    CPen penRed(PS_SOLID, 5, RGB(255, 0, 0));
    CPen* pOldPen;

    dc.SetBkMode(TRANSPARENT);
    dc.SetTextColor(RGB(0, 0, 0));

    // 도로 그리기
    pOldPen = dc.SelectObject(&penBlue);
    for (int i = 0; i < m_nodes.size(); i++) {
        for (const auto& edge : m_adj[i]) {
            if (i < edge.to) {
                CPoint p1 = m_nodes[i].pt;
                CPoint p2 = m_nodes[edge.to].pt;

                dc.MoveTo(p1);
                dc.LineTo(p2);

                int midX = (p1.x + p2.x) / 2;
                int midY = (p1.y + p2.y) / 2;
                CString strDist;
                strDist.Format(_T("%.0f"), edge.weight);
                dc.TextOutW(midX, midY, strDist);
            }
        }
    }
    dc.SelectObject(pOldPen);

    // 최단 경로
    if (m_shortestPath.size() > 1) {
        pOldPen = dc.SelectObject(&penRed);
        dc.MoveTo(m_nodes[m_shortestPath[0]].pt);
        for (size_t i = 1; i < m_shortestPath.size(); i++) {
            dc.LineTo(m_nodes[m_shortestPath[i]].pt);
        }
        dc.SelectObject(pOldPen);
    }

    // 노드 그리기
    CBrush brushNormal(RGB(0, 0, 0));
    CBrush brushSel(RGB(0, 255, 0));
    CBrush* pOldBrush;

    for (int i = 0; i < m_nodes.size(); i++) {
        if (i == m_sel1 || i == m_sel2)
            pOldBrush = dc.SelectObject(&brushSel);
        else
            pOldBrush = dc.SelectObject(&brushNormal);

        CPoint p = m_nodes[i].pt;
        dc.Ellipse(p.x - 5, p.y - 5, p.x + 5, p.y + 5);
        dc.SelectObject(pOldBrush);
    }
}

double CChildView::GetDistance(CPoint p1, CPoint p2)
{
    double dx = p1.x - p2.x;
    double dy = p1.y - p2.y;
    return std::sqrt(dx * dx + dy * dy);
}

// =======================
// 좌클릭: 점 생성 및 연결
// =======================
void CChildView::OnLButtonDown(UINT nFlags, CPoint point)
{
    // Ctrl + Click: 점 생성
    if (nFlags & MK_CONTROL) {
        int id = (int)m_nodes.size();
        m_nodes.push_back(Node(id, point));
        m_adj.resize(id + 1);
        Invalidate();
        return;
    }

    // Alt 키 확인
    if (GetAsyncKeyState(VK_MENU) & 0x8000) {
        int closestIdx = -1;
        double minDst = 10000.0;

        for (int i = 0; i < m_nodes.size(); i++) {
            double d = GetDistance(point, m_nodes[i].pt);
            if (d < 15.0 && d < minDst) {
                minDst = d;
                closestIdx = i;
            }
        }

        if (closestIdx != -1) {
            // Shift + Alt: 최단 경로
            if (GetAsyncKeyState(VK_SHIFT) & 0x8000) {
                if (m_sel1 == -1) m_sel1 = closestIdx;
                else {
                    m_sel2 = closestIdx;
                    RunDijkstra(m_sel1, m_sel2);
                }
            }
            // Alt Only: 도로 연결
            else {
                if (m_sel1 == -1) m_sel1 = closestIdx;
                else {
                    if (m_sel2 != -1) m_sel1 = m_sel2;
                    m_sel2 = closestIdx;

                    if (m_sel1 != m_sel2) {
                        bool exists = false;
                        for (const auto& e : m_adj[m_sel1]) {
                            if (e.to == m_sel2) { exists = true; break; }
                        }

                        if (!exists) {
                            double w = GetDistance(m_nodes[m_sel1].pt, m_nodes[m_sel2].pt);
                            m_adj[m_sel1].push_back(Edge(m_sel2, w));
                            m_adj[m_sel2].push_back(Edge(m_sel1, w));
                            m_shortestPath.clear();
                        }
                    }
                }
            }
            Invalidate();
        }
        return;
    }
    CWnd::OnLButtonDown(nFlags, point);
}

// =======================
// [수정됨] 우클릭: 점 삭제 구현
// =======================
void CChildView::OnRButtonDown(UINT nFlags, CPoint point)
{
    // 가장 가까운 점 찾기
    int target = -1;
    double minDst = 10000.0;

    for (int i = 0; i < m_nodes.size(); i++) {
        double d = GetDistance(point, m_nodes[i].pt);
        if (d < 15.0 && d < minDst) {
            minDst = d;
            target = i;
        }
    }

    if (target != -1) {
        if (MessageBox(_T("이 점을 삭제하시겠습니까?"), _T("삭제 확인"), MB_YESNO) == IDYES) {

            // 1. 노드 삭제
            m_nodes.erase(m_nodes.begin() + target);
            // 2. 해당 노드의 인접 리스트 삭제
            m_adj.erase(m_adj.begin() + target);

            // 3. 다른 노드들의 간선 정보 수정 (인덱스 밀림 보정)
            for (auto& edges : m_adj) {
                // 삭제된 노드(target)로 가는 간선 삭제
                auto it = std::remove_if(edges.begin(), edges.end(),
                    [target](const Edge& e) { return e.to == target; });
                edges.erase(it, edges.end());

                // 삭제된 노드 뒤에 있던 노드들의 인덱스 감소
                for (auto& e : edges) {
                    if (e.to > target) e.to--;
                }
            }

            // 초기화
            m_sel1 = -1;
            m_sel2 = -1;
            m_shortestPath.clear();

            Invalidate();
        }
    }

    CWnd::OnRButtonDown(nFlags, point);
}

// =======================
// [수정됨] 키보드: 'X' 키로 선 삭제
// =======================
void CChildView::OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags)
{
    // 'X' 키 (대소문자 무관)
    if (nChar == 'X' || nChar == 'x') {

        if (m_sel1 != -1 && m_sel2 != -1 && m_sel1 != m_sel2) {
            bool deleted = false;

            // sel1에서 sel2 삭제
            auto& list1 = m_adj[m_sel1];
            for (auto it = list1.begin(); it != list1.end(); ) {
                if (it->to == m_sel2) {
                    it = list1.erase(it);
                    deleted = true;
                }
                else {
                    ++it;
                }
            }

            // sel2에서 sel1 삭제
            auto& list2 = m_adj[m_sel2];
            for (auto it = list2.begin(); it != list2.end(); ) {
                if (it->to == m_sel1) {
                    it = list2.erase(it);
                    deleted = true;
                }
                else {
                    ++it;
                }
            }

            if (deleted) {
                MessageBox(_T("도로(선)를 삭제했습니다."));
                m_shortestPath.clear();
                Invalidate();
            }
            else {
                MessageBox(_T("선택된 두 점 사이에 연결된 도로가 없습니다."));
            }
        }
        else {
            MessageBox(_T("선을 삭제하려면 Alt+클릭으로 두 점을 먼저 선택하세요."));
        }
    }

    CWnd::OnKeyDown(nChar, nRepCnt, nFlags);
}

// =======================
// 다익스트라 알고리즘
// =======================
void CChildView::RunDijkstra(int startNode, int endNode)
{
    if (startNode == -1 || endNode == -1) return;

    int n = (int)m_nodes.size();

    // max() 매크로 충돌 방지용 괄호
    std::vector<double> dist(n, (std::numeric_limits<double>::max)());
    std::vector<int> parent(n, -1);

    std::priority_queue<std::pair<double, int>, std::vector<std::pair<double, int>>, std::greater<std::pair<double, int>>> pq;

    dist[startNode] = 0;
    pq.push({ 0, startNode });

    while (!pq.empty()) {
        double d = pq.top().first;
        int u = pq.top().second;
        pq.pop();

        if (d > dist[u]) continue;
        if (u == endNode) break;

        for (const auto& edge : m_adj[u]) {
            int v = edge.to;
            double weight = edge.weight;
            if (dist[u] + weight < dist[v]) {
                dist[v] = dist[u] + weight;
                parent[v] = u;
                pq.push({ dist[v], v });
            }
        }
    }

    m_shortestPath.clear();
    if (dist[endNode] == (std::numeric_limits<double>::max)()) {
        MessageBox(_T("경로가 존재하지 않습니다."));
        return;
    }

    int curr = endNode;
    while (curr != -1) {
        m_shortestPath.push_back(curr);
        curr = parent[curr];
    }
    Invalidate();
}