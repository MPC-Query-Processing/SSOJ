import numpy as np

n = [628166, 1256332, 2512664, 10050156]
time = [10.21, 22.89, 50.17, 275.36]
comm = [3273.65, 7482.4, 15231.9, 67336.5]

import math

nlogn = [i * math.ceil(math.log2(i)) for i in n]

print (np.sum(time) / np.sum(nlogn))
print (np.sum(comm) / np.sum(nlogn))