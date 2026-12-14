#!/usr/bin/env python3
# Scaffold of the offline training step of the Adaptive Enemy AI spec. Not tested with a real run.
"""Stage A of the training: distil the analytic value engine into the policy network.

Usage: python3 tools/train_policy.py dataset.bin out.weights [epochs]

dataset.bin is written by DatasetRecorder::save (build/train_data --out dataset.bin), out.weights is read by PolicyNet::load.
Architecture and the weight order are fixed by source/game/enemy/ai/PolicyNet.h (20165 float32 weights, layers stored as W[out][in] then b).
Stage B (PPO with the KL anchor and the corridor) is not here yet: it needs the simulator as a vectorised environment.
"""
import struct
import sys
import numpy as np
import torch
import torch.nn as nn
import torch.nn.functional as F

S, P, A = 30, 22, 28


def read_dataset(path):
    data = open(path, "rb").read()
    assert data[:4] == b"EAID"
    version, count = struct.unpack_from("<II", data, 4)
    pos = 12
    out = []
    for _ in range(count):
        state = np.frombuffer(data, "<f4", S, pos); pos += 4 * S
        prof = np.frombuffer(data, "<f4", P, pos); pos += 4 * P
        (n,) = struct.unpack_from("<I", data, pos); pos += 4
        acts = np.frombuffer(data, "<f4", n * A, pos).reshape(n, A); pos += 4 * n * A
        teacher = np.frombuffer(data, "<f4", n, pos); pos += 4 * n
        intent = np.frombuffer(data, "<f4", 3, pos); pos += 12
        (p_att,) = struct.unpack_from("<f", data, pos); pos += 4
        out.append((state, prof, acts, teacher, intent, p_att))
    return out


class Net(nn.Module):
    def __init__(self):
        super().__init__()
        self.l1, self.l2 = nn.Linear(S + P, 64), nn.Linear(64, 64)
        self.la = nn.Linear(A, 32)
        self.l3, self.l4, self.l5 = nn.Linear(96, 64), nn.Linear(64, 32), nn.Linear(32, 1)
        self.l6, self.l7 = nn.Linear(68, 32), nn.Linear(32, 3)
        self.l8, self.l9 = nn.Linear(64, 16), nn.Linear(16, 1)

    def forward(self, state, prof, acts):
        hc = F.relu(self.l2(F.relu(self.l1(torch.cat([state, prof])))))
        ha = F.relu(self.la(acts))
        z = torch.cat([hc.expand(acts.shape[0], -1), ha], 1)
        score = 10 * self.l5(F.relu(self.l4(F.relu(self.l3(z))))).squeeze(1)
        q = torch.cat([hc, score.max().view(1) / 10, score.mean().view(1) / 10, torch.tensor([acts.shape[0] / 12.0]), prof[15:16]])
        intent = self.l7(F.relu(self.l6(q)))
        p_att = self.l9(F.relu(self.l8(hc)))
        return score, intent, p_att

    def export(self, path):
        with open(path, "wb") as f:
            f.write(b"EAIN")
            f.write(struct.pack("<IIII", 1, S, P, A))
            for layer in [self.l1, self.l2, self.la, self.l3, self.l4, self.l5, self.l6, self.l7, self.l8, self.l9]:
                f.write(layer.weight.detach().numpy().astype("<f4").tobytes())
                f.write(layer.bias.detach().numpy().astype("<f4").tobytes())


def main():
    data = read_dataset(sys.argv[1])
    epochs = int(sys.argv[3]) if len(sys.argv) > 3 else 20
    net = Net()
    assert sum(p.numel() for p in net.parameters()) == 20165
    opt = torch.optim.Adam(net.parameters(), 1e-3)
    ref = 15.0
    for epoch in range(epochs):
        total = 0.0
        for state, prof, acts, teacher, intent, p_att in data:
            score, logits, p = net(torch.from_numpy(state), torch.from_numpy(prof), torch.from_numpy(acts))
            loss = F.huber_loss(score / ref, torch.from_numpy(teacher) / ref)
            loss = loss - (torch.from_numpy(intent) * F.log_softmax(logits, 0)).sum()
            loss = loss + F.binary_cross_entropy_with_logits(p, torch.tensor([p_att]))
            opt.zero_grad(); loss.backward(); opt.step()
            total += loss.item()
        print(f"epoch {epoch + 1}: loss {total / max(1, len(data)):.4f}")
    net.export(sys.argv[2])


if __name__ == "__main__":
    main()
