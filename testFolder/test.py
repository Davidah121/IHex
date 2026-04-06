import time

total = 0
it = 0
while(it < 10):
	t1 = time.time_ns()
	x = 0
	while(x < 1000000):
		x = x+1
	t2 = time.time_ns()
	total += t2-t1
	it+=1

print("AVG Time taken in nanos: ", total/10) # 47709400ns

#Lua was 0.03 seconds so 30000000ns approx