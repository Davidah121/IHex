package testFolder;
import java.lang.*;

class MainClass
{
	public static void main(String[] args)
	{
		long t1 = System.nanoTime();
		long x = 0;
		while(x < 1000000)
			x++;
		long t2 = System.nanoTime();
		System.out.println("Time Taken = " + (t2-t1)); //1241400
	}
};
