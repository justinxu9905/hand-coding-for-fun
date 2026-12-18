package raft

import (
	"slices"
	"testing"
)

func checkLog(t *testing.T, n *Node, entries ...Entry) {
	t.Helper()
	want := append([]Entry{{}}, entries...)
	if !slices.Equal(n.Log, want) {
		t.Fatalf("node %d log = %v, want %v", n.ID, n.Log, want)
	}
}

func checkApply(t *testing.T, n *Node, want ...string) {
	t.Helper()
	if got := n.Apply(); !slices.Equal(got, want) {
		t.Fatalf("node %d applied %q, want %q", n.ID, got, want)
	}
}

func elect(t *testing.T, n *Node, voters ...*Node) {
	t.Helper()
	wantTerm := n.Term + 1
	req := n.StartElection()
	for _, voter := range voters {
		term, granted := voter.RequestVote(req)
		n.HandleVote(voter.ID, term, granted)
	}

	if n.Role != Leader || n.Term != wantTerm {
		t.Fatalf("expected node %d to win the election in term %d", n.ID, wantTerm)
	}
}

// Deliver one AppendEntries request and its reply.
func replicate(leader, peer *Node) bool {
	req := leader.AppendFor(peer.ID)
	term, ok := peer.AppendEntries(req)
	leader.HandleAppend(peer.ID, req, term, ok)
	return ok
}

func TestSingleNode(t *testing.T) {
	n := NewNode(0, 1)
	if n.Role != Follower || n.Term != 0 || n.Propose("ignored") {
		t.Fatal("a new node should be a term 0 follower and reject proposals")
	}
	checkLog(t, n)

	elect(t, n)
	if !n.Propose("x") || n.CommitIndex != 1 {
		t.Fatal("a single leader should accept and commit immediately")
	}
	checkLog(t, n, Entry{1, "x"})
	checkApply(t, n, "x")
	checkApply(t, n)
}

func TestElectionRequiresDistinctVotesInOneTerm(t *testing.T) {
	n := NewNode(1, 4)
	req := n.StartElection()
	if req != (VoteRequest{Term: 1, CandidateID: 1}) || n.Role != Candidate || n.Term != 1 {
		t.Fatalf("expected a term 1 candidate with an empty log, got %+v", req)
	}
	if _, granted := n.RequestVote(VoteRequest{Term: 1, CandidateID: 2}); granted {
		t.Fatal("the candidate already voted for itself")
	}

	n.HandleVote(0, 1, true)
	n.HandleVote(0, 1, true)
	n.HandleVote(2, 1, false)
	if n.Role != Candidate || n.Propose("ignored") {
		t.Fatal("two votes out of four are insufficient to lead")
	}
	checkLog(t, n)

	n.StartElection()
	n.HandleVote(3, 1, true)
	n.HandleVote(2, 2, true)
	if n.Term != 2 || n.Role != Candidate {
		t.Fatal("a retry should discard previous votes and ignore late replies")
	}

	n.HandleVote(0, 2, true)
	if n.Role != Leader {
		t.Fatal("three votes out of four should win")
	}
}

func TestVoteEligibility(t *testing.T) {
	n := NewNode(0, 3)
	n.AppendEntries(AppendRequest{Term: 2, LeaderID: 1, Entries: []Entry{{1, "x"}, {2, "y"}}})
	req := n.StartElection()
	if req.Term != 3 || req.LastLogIndex != 2 || req.LastLogTerm != 2 {
		t.Fatalf("vote request must describe the last log entry, got %+v", req)
	}

	for _, tc := range []struct {
		req  VoteRequest
		want bool
	}{
		{VoteRequest{4, 1, 3, 1}, false}, // Longer log, older last term.
		{VoteRequest{4, 2, 1, 2}, false}, // Same last term, shorter log.
		{VoteRequest{4, 1, 2, 2}, true},
		{VoteRequest{4, 1, 2, 2}, true},  // Repeated request.
		{VoteRequest{4, 2, 2, 2}, false}, // Already voted for another node.
		{VoteRequest{5, 2, 1, 3}, true},  // Shorter log, newer last term.
		{VoteRequest{4, 1, 2, 2}, false}, // Stale term.
	} {
		wantTerm := max(n.Term, tc.req.Term)
		term, granted := n.RequestVote(tc.req)
		if term != wantTerm || granted != tc.want {
			t.Fatalf("RequestVote(%+v) = (%d, %t), want (%d, %t)", tc.req, term, granted, wantTerm, tc.want)
		}
		if n.Term != wantTerm || n.Role != Follower {
			t.Fatalf("expected a follower in term %d after %+v", wantTerm, tc.req)
		}
	}
}

func TestStepDown(t *testing.T) {
	n := NewNode(0, 3)
	n.StartElection()
	term, ok := n.AppendEntries(AppendRequest{Term: 1, LeaderID: 1})
	n.HandleVote(2, 1, true)
	if !ok || term != 1 || n.Role != Follower {
		t.Fatal("a same-term heartbeat should end the election")
	}

	n.StartElection()
	n.HandleVote(1, 3, false)
	if n.Term != 3 || n.Role != Follower {
		t.Fatal("a higher-term vote reply should end the election")
	}

	elect(t, n, NewNode(1, 3))
	n.HandleAppend(2, n.AppendFor(2), 5, false)
	if n.Term != 5 || n.Role != Follower || n.Propose("ignored") {
		t.Fatal("a higher-term append reply should make the leader step down")
	}
}

func TestAppendEntries(t *testing.T) {
	n := NewNode(0, 3)
	x, y, z := Entry{1, "x"}, Entry{2, "y"}, Entry{2, "z"}
	req := AppendRequest{Term: 2, LeaderID: 1, Entries: []Entry{x, y, z}}
	for i := 0; i < 2; i++ {
		if term, ok := n.AppendEntries(req); !ok || term != 2 {
			t.Fatal("a matching append should succeed, including retries")
		}
	}
	checkLog(t, n, x, y, z)

	for _, bad := range []AppendRequest{
		{Term: 1, LeaderID: 1},
		{Term: 3, LeaderID: 2, PrevLogIndex: 4, PrevLogTerm: 2},
		{Term: 3, LeaderID: 2, PrevLogIndex: 2, PrevLogTerm: 1},
	} {
		wantTerm := max(n.Term, bad.Term)
		if term, ok := n.AppendEntries(bad); ok || term != wantTerm || n.Term != wantTerm {
			t.Fatalf("AppendEntries(%+v) = (%d, %t), want (%d, false)", bad, term, ok, wantTerm)
		}
		checkLog(t, n, x, y, z)
	}

	heartbeat := AppendRequest{Term: 3, LeaderID: 2, PrevLogIndex: 1, PrevLogTerm: 1, LeaderCommit: 2}
	if _, ok := n.AppendEntries(heartbeat); !ok || n.CommitIndex != 1 {
		t.Fatal("a heartbeat can commit only through the matched prefix")
	}
	checkLog(t, n, x, y, z)
	checkApply(t, n, "x")

	replacement := Entry{3, "new"}
	req = AppendRequest{Term: 3, LeaderID: 2, Entries: []Entry{x, replacement}, LeaderCommit: 2}
	if _, ok := n.AppendEntries(req); !ok || n.CommitIndex != 2 {
		t.Fatal("a conflicting entry should replace the uncommitted suffix")
	}
	n.AppendEntries(heartbeat)
	if n.CommitIndex != 2 {
		t.Fatal("a delayed heartbeat must not roll back the commit index")
	}
	checkLog(t, n, x, replacement)
	checkApply(t, n, "new")
}

func TestReplicationAndCommit(t *testing.T) {
	a, b, c := NewNode(0, 4), NewNode(1, 4), NewNode(2, 4)
	elect(t, a, b, c)
	a.Propose("x")
	first := a.AppendFor(b.ID)
	term, ok := b.AppendEntries(first)

	// The reply from b only covers x, even though a now has y too.
	a.Propose("y")
	a.HandleAppend(b.ID, first, term, ok)
	a.HandleAppend(b.ID, first, term, ok)
	if a.CommitIndex != 0 {
		t.Fatal("a duplicate reply cannot turn two replicas into a majority of four")
	}
	checkApply(t, a)

	if !replicate(a, c) || a.CommitIndex != 1 || c.CommitIndex != 0 {
		t.Fatal("only x has a majority, and c has not learned of the commit yet")
	}
	checkApply(t, a, "x")
	checkApply(t, c)

	if !replicate(a, b) || a.CommitIndex != 2 || b.CommitIndex != 1 {
		t.Fatal("replicating y to b should commit y on a and announce x to b")
	}
	checkApply(t, a, "y")
	checkApply(t, b, "x")

	msg := a.AppendFor(c.ID)
	if msg.PrevLogIndex != 2 || msg.PrevLogTerm != 1 || len(msg.Entries) != 0 || msg.LeaderCommit != 2 {
		t.Fatalf("expected a heartbeat announcing commit 2, got %+v", msg)
	}
	c.AppendEntries(msg)
	checkApply(t, c, "x", "y")
	checkApply(t, c)
}

func TestLeaderChangeAndLogRepair(t *testing.T) {
	a, b, c := NewNode(0, 3), NewNode(1, 3), NewNode(2, 3)
	elect(t, a, b)
	a.Propose("x")
	b.AppendEntries(a.AppendFor(b.ID)) // The reply is lost.

	// Isolate a. It can still accept a proposal, but cannot commit it.
	a.Propose("orphan")
	checkLog(t, a, Entry{1, "x"}, Entry{1, "orphan"})
	checkApply(t, a)

	elect(t, b, c)
	if replicate(b, c) {
		t.Fatal("c lacks x and should reject the initial heartbeat")
	}
	if !replicate(b, c) {
		t.Fatal("b should back up and send x on retry")
	}
	checkLog(t, c, Entry{1, "x"})
	if b.CommitIndex != 0 {
		t.Fatal("a majority for an old-term entry alone cannot advance the commit index")
	}

	b.Propose("y")
	if !replicate(b, c) || b.CommitIndex != 2 {
		t.Fatal("committing y in term 2 should also commit x")
	}

	// Reconnect a and announce the commit to c.
	if !replicate(b, a) || a.Role != Follower || !replicate(b, c) {
		t.Fatal("the new leader should bring both followers up to date")
	}
	for _, n := range []*Node{a, b, c} {
		checkLog(t, n, Entry{1, "x"}, Entry{2, "y"})
		checkApply(t, n, "x", "y")
	}
}
