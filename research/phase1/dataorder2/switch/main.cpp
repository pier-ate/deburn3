int sw_dense(int); int sw_sparse(int);
extern "C" __declspec(dllexport) int HarnessEntry(int i) { return sw_dense(i) + sw_sparse(i); }
