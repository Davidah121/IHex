require('os')

-- t1 = os.clock()
x = 0
while(x < 1000000) do
	x = x+1
end
t2 = os.clock()

print("Time Taken ", t2)