// Implement one Raft node for a fixed cluster of Size nodes with IDs 0 to Size-1.
// The goal is for all nodes to apply the same commands in the same order,
// even if a leader loses contact with the majority and is replaced.
//
// Fill in the TODOs. The tests trigger timeouts and deliver RPCs one at a time.
// Requests and replies may be delayed, dropped or repeated. Keep state in
// memory. No timers, networking, goroutines or disk I/O are needed.
// See Figure 2 of https://raft.github.io/raft.pdf for the protocol.
//
// Run from this directory with go test raft.go raft_test.go
package raft

type Role int

const (
	Follower Role = iota
	Candidate
	Leader
)

type Entry struct {
	Term    int
	Command string
}

type VoteRequest struct {
	Term, CandidateID         int
	LastLogIndex, LastLogTerm int
}

type AppendRequest struct {
	Term, LeaderID            int
	PrevLogIndex, PrevLogTerm int
	Entries                   []Entry
	LeaderCommit              int
}

// On any higher-term request or reply, adopt that term, clear the vote and
// become a follower. Reject older requests and ignore older replies.
type Node struct {
	ID, Size    int
	Role        Role
	Term        int
	Log         []Entry // Log[0] is a permanent dummy entry. Commands start at 1.
	CommitIndex int     // Highest committed index. It never decreases.

	// TODO: Add any other state you need.
}

func NewNode(id, size int) *Node {
	return &Node{ID: id, Size: size, Role: Follower, Log: []Entry{{}}}
}

// StartElection handles a follower or candidate timeout. Increment Term,
// become a candidate and vote for yourself. Return a request with your ID,
// term and last log index and term. A single node wins immediately.
func (n *Node) StartElection() VoteRequest {
	// TODO
	return VoteRequest{}
}

// RequestVote returns the current term and whether the vote was granted.
// Vote for at most one candidate per term. Allow retries by that candidate.
// Its log must be at least as up to date as yours, comparing last term first,
// then last index.
func (n *Node) RequestVote(req VoteRequest) (term int, granted bool) {
	// TODO
	return n.Term, false
}

// HandleVote counts each peer once. A strict majority, including yourself,
// wins the current election. A new leader starts with no confirmed matches
// on other nodes and initially probes each peer at the end of its own log.
// Do not append a no-op entry on election.
func (n *Node) HandleVote(peer, term int, granted bool) {
	// TODO
}

// Propose appends a command in the current term only if this node is leader.
// Return whether it was accepted. A single-node leader commits immediately.
func (n *Node) Propose(command string) bool {
	// TODO
	return false
}

// AppendFor builds a leader's next request for this peer. Include the previous
// index and term, all pending entries (empty for a heartbeat) and CommitIndex.
func (n *Node) AppendFor(peer int) AppendRequest {
	// TODO
	return AppendRequest{}
}

// AppendEntries returns the current term and whether the log prefix matched.
// A candidate steps down on a same-term request. Reject a missing or mismatched
// previous entry. Keep matching entries, truncate at the first conflict and
// append missing entries. On success, advance CommitIndex up to the smaller
// of LeaderCommit and PrevLogIndex + len(Entries), even on a heartbeat.
func (n *Node) AppendEntries(req AppendRequest) (term int, success bool) {
	// TODO
	return n.Term, false
}

// HandleAppend records the peer's progress on success. On a prefix mismatch,
// back up so the next AppendFor retries earlier. Count each node once, including
// yourself. Commit through the highest entry from this term held by a majority.
func (n *Node) HandleAppend(peer int, req AppendRequest, term int, success bool) {
	// TODO
}

// Apply returns newly committed commands in log order, once per entry.
func (n *Node) Apply() []string {
	// TODO
	return nil
}
