package com.roundlink.dial;

import java.util.Calendar;
import java.util.Locale;
import static com.roundlink.dial.DialProtocol.*;

public final class DialProtocolTest {
    private static void check(boolean passed) {
        if (!passed) throw new AssertionError();
    }

    public static void main(String[] args) {
        check(afterMiss(Step.AUTO,29,true)==Action.REQUEST);
        check(afterMiss(Step.AUTO,30,true)==Action.SAVE);
        check(afterMiss(Step.AUTO,35,true)==Action.SAVE);
        check(afterMiss(Step.AUTO,35,false)==Action.REQUEST);
        check(afterMiss(Step.SAVED,35,true)==Action.REQUEST);
        check(afterMiss(Step.MANUAL,35,true)==Action.STOP);
        check(matches("", "DIAL-012A"));
        check(matches("DIAL-012A", "DIAL-012A"));
        check(!matches("DIAL-012A", "DIAL-012B"));
        check(!matches("", "OTHER"));
        check(!matches("", null));

        Locale.setDefault(Locale.FRANCE);
        Calendar now=Calendar.getInstance();
        now.set(2026, Calendar.DECEMBER, 22, 23, 59, 59);
        check(seconds(now)==86399);
        check(fix(1.4f,1234567000000L,8.75f,now).equals("/fix?v=1.4000&t=1234.567&a=8.75&m=1439"));
        now.add(Calendar.SECOND,1);
        check(seconds(now)==0);
        check(gpsProblem(3000000000L,35,0)==null);
        check(gpsProblem(3000000001L,35,0)!=null);
        check(gpsProblem(0,35.1f,1)!=null);
        check(gpsProblem(0,Float.NaN,1)!=null);
        check(gpsProblem(0,5,Float.NaN)!=null);
        check(gpsProblem(0,5,-1)!=null);
        check(gpsProblem(0,5,100.1f)!=null);
        check(kmh(0.49f)==0 && kmh(0.5f)==2 && kmh(1.4f)==5);
        System.out.println("PASS Wi-Fi decision paths, device matching, clock, GPS filtering, walking speeds");
    }
}
