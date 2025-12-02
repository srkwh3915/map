// ChildView.h : CChildView 클래스의 인터페이스
//

#pragma once
#include <vector>
#include <queue>
#include <cmath>
#include <atlimage.h>

// 정점(Node) 구조체
struct Node {
    int id;
    CPoint pt;
    Node(int _id, CPoint _pt) : id(_id), pt(_pt) {}
};

// 간선(Edge) 구조체
struct Edge {
    int to;
    double weight;
    Edge(int _to, double _weight) : to(_to), weight(_weight) {}
};

// CChildView 창
class CChildView : public CWnd
{
    // 생성입니다.
public:
    CChildView();

    // 특성입니다.
public:
    // 데이터 변수들
    CImage m_bgImage;                       // 배경 지도 이미지
    std::vector<Node> m_nodes;              // 노드 리스트
    std::vector<std::vector<Edge>> m_adj;   // 인접 리스트
    std::vector<int> m_shortestPath;        // 최단 경로 결과

    int m_sel1; // 첫 번째 선택된 노드
    int m_sel2; // 두 번째 선택된 노드

    // 헬퍼 함수
    double GetDistance(CPoint p1, CPoint p2);
    void RunDijkstra(int startNode, int endNode);

    // 작업입니다.
public:

    // 재정의입니다.
protected:
    virtual BOOL PreCreateWindow(CREATESTRUCT& cs);

    // 구현입니다.
public:
    virtual ~CChildView();

    // 생성된 메시지 맵 함수
protected:
    afx_msg void OnPaint();
    afx_msg void OnLButtonDown(UINT nFlags, CPoint point);
    afx_msg void OnRButtonDown(UINT nFlags, CPoint point); // [중요] 여기에 선언이 있어야 작동함
    afx_msg void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
    DECLARE_MESSAGE_MAP()
};